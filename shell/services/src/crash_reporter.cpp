// XROS Crash Reporter Implementation
// Aquesa XROS — Spatial Operating System

#include "xros/services/crash_reporter.hpp"
#include "xros/hal/logger.hpp"
#include "xros/version.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <atomic>
#include <mutex>
#include <random>

namespace fs = std::filesystem;
namespace xros {
namespace services {

// ─── UUID helper ───────────────────────────────────────────────────────────
static std::string makeUUID() {
    std::mt19937_64 rng(std::chrono::steady_clock::now().time_since_epoch().count());
    std::uniform_int_distribution<uint32_t> dist(0, 0xFFFFFFFF);
    char buf[40];
    snprintf(buf, sizeof(buf), "%08x-%04x-%04x-%04x-%08x%04x",
             dist(rng), dist(rng) & 0xFFFF, 0x4000 | (dist(rng) & 0x0FFF),
             0x8000 | (dist(rng) & 0x3FFF),
             dist(rng), dist(rng) & 0xFFFF);
    return buf;
}

// ─── Impl ──────────────────────────────────────────────────────────────────
struct CrashReporter::Impl {
    std::string              logDir;
    std::atomic<bool>        telemetryConsent{false};
    mutable std::mutex       mtx;

    // Parse the filename "crash_YYYYMMDD_HHMMSS_sigN.log" for metadata
    CrashReport parseLogFile(const fs::path& path) const {
        CrashReport r;
        r.reportId    = makeUUID();
        r.xrosVersion = xros::version::XROS_VERSION_STRING;
        r.buildTarget = xros::version::XROS_BUILD_TARGET;
        r.logFilePath = path.string();

        // Extract signal from filename
        std::string fname = path.stem().string(); // e.g. crash_20260831_120000_sig11
        auto sigPos = fname.rfind("_sig");
        if (sigPos != std::string::npos) {
            r.signum = std::stoi(fname.substr(sigPos + 4));
            r.signalName = "SIG" + fname.substr(sigPos + 4); // simplified
        }

        // Extract timestamp from filename
        auto parts = fname.substr(6); // after "crash_"
        if (parts.size() >= 15) {
            r.timestamp = parts.substr(0, 8) + "T" + parts.substr(9, 6) + "Z";
        } else {
            r.timestamp = "unknown";
        }

        // Read stack trace from file
        std::ifstream f(path);
        if (f.is_open()) {
            std::stringstream ss;
            ss << f.rdbuf();
            r.stackTrace = ss.str();
        }
        return r;
    }
};

// ─── Singleton ─────────────────────────────────────────────────────────────
CrashReporter& CrashReporter::get() {
    static CrashReporter instance;
    return instance;
}
CrashReporter::CrashReporter()  : m_impl(new Impl) {}
CrashReporter::~CrashReporter() { delete m_impl; }

// ─── Lifecycle ─────────────────────────────────────────────────────────────
bool CrashReporter::initialize(const std::string& logDir) {
    m_impl->logDir = logDir;
    // Ensure directory exists
    std::error_code ec;
    fs::create_directories(logDir, ec);
    hal::Logger::get().info("CrashReporter",
        "Initialized. Log dir: " + logDir +
        " | Telemetry: " + (m_impl->telemetryConsent ? "ON" : "OFF"));
    return true;
}

void CrashReporter::shutdown() {
    hal::Logger::get().info("CrashReporter", "Shutdown.");
}

// ─── Consent ───────────────────────────────────────────────────────────────
void CrashReporter::setTelemetryConsent(bool enabled) {
    m_impl->telemetryConsent.store(enabled);
    hal::Logger::get().info("CrashReporter",
        std::string("Telemetry consent: ") + (enabled ? "ENABLED" : "DISABLED"));
}

bool CrashReporter::telemetryConsentEnabled() const {
    return m_impl->telemetryConsent.load();
}

// ─── Collection ────────────────────────────────────────────────────────────
std::vector<CrashReport> CrashReporter::collectPendingReports() {
    std::vector<CrashReport> reports;
    std::error_code ec;
    if (!fs::is_directory(m_impl->logDir, ec)) return reports;

    for (const auto& entry : fs::directory_iterator(m_impl->logDir, ec)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".log") continue;
        if (entry.path().filename().string().rfind("crash_", 0) != 0) continue;
        reports.push_back(m_impl->parseLogFile(entry.path()));
    }
    return reports;
}

void CrashReporter::processPendingReports(CrashReportCallback cb) {
    auto reports = collectPendingReports();
    hal::Logger::get().info("CrashReporter",
        "Processing " + std::to_string(reports.size()) + " pending crash report(s).");

    for (auto& report : reports) {
        // Write structured JSON alongside the raw log
        std::string jsonPath = report.logFilePath + ".json";
        std::ofstream jsonFile(jsonPath);
        if (jsonFile.is_open()) {
            jsonFile << generateJsonReport(report);
        }

        // Upload if consent given (in production: POST to diagnostics endpoint)
        bool uploaded = false;
        if (m_impl->telemetryConsent.load()) {
            hal::Logger::get().info("CrashReporter",
                "Telemetry consent granted — report " + report.reportId + " would be uploaded.");
            // In production: upload(report); uploaded = true;
        }

        report.uploaded = uploaded;
        if (cb) cb(report, uploaded);
    }
}

// ─── Manual reporting ──────────────────────────────────────────────────────
void CrashReporter::submitReport(const CrashReport& report, CrashReportCallback cb) {
    std::string jsonPath = m_impl->logDir + "/manual_" + report.reportId + ".json";
    std::ofstream f(jsonPath);
    if (f.is_open()) f << generateJsonReport(report);
    bool uploaded = false;
    if (m_impl->telemetryConsent.load()) {
        hal::Logger::get().info("CrashReporter", "Manual report submitted: " + report.reportId);
    }
    if (cb) cb(report, uploaded);
}

// ─── Local management ──────────────────────────────────────────────────────
bool CrashReporter::deleteAllReports() {
    std::error_code ec;
    size_t count = 0;
    for (const auto& entry : fs::directory_iterator(m_impl->logDir, ec)) {
        if (entry.is_regular_file()) {
            fs::remove(entry.path(), ec);
            ++count;
        }
    }
    hal::Logger::get().info("CrashReporter",
        "Deleted " + std::to_string(count) + " crash report file(s).");
    return !ec;
}

std::string CrashReporter::reportDirectory() const { return m_impl->logDir; }

size_t CrashReporter::pendingReportCount() const {
    size_t count = 0;
    std::error_code ec;
    if (!fs::is_directory(m_impl->logDir, ec)) return 0;
    for (const auto& entry : fs::directory_iterator(m_impl->logDir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".log") ++count;
    }
    return count;
}

// ─── JSON serialisation ────────────────────────────────────────────────────
std::string CrashReporter::generateJsonReport(const CrashReport& r) const {
    std::ostringstream oss;
    auto esc = [](const std::string& s) -> std::string {
        std::string out;
        for (char c : s) {
            if (c == '"')       out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else                out += c;
        }
        return out;
    };
    oss << "{\n";
    oss << "  \"report_id\": \""    << esc(r.reportId)    << "\",\n";
    oss << "  \"timestamp\": \""    << esc(r.timestamp)   << "\",\n";
    oss << "  \"xros_version\": \"" << esc(r.xrosVersion) << "\",\n";
    oss << "  \"build_target\": \"" << esc(r.buildTarget) << "\",\n";
    oss << "  \"signal\": "         << r.signum            << ",\n";
    oss << "  \"signal_name\": \""  << esc(r.signalName)  << "\",\n";
    oss << "  \"log_file\": \""     << esc(r.logFilePath) << "\",\n";
    oss << "  \"uploaded\": "       << (r.uploaded ? "true" : "false") << ",\n";
    oss << "  \"stack_trace\": \""  << esc(r.stackTrace)  << "\"\n";
    oss << "}\n";
    return oss.str();
}

} // namespace services
} // namespace xros
