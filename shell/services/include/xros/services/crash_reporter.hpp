// XROS Crash Reporter — Phase 7: Production Diagnostics
// Aquesa XROS — Spatial Operating System
//
// The CrashReporter reads crash logs written by CrashHandler and converts them
// into structured JSON reports.  Reports are stored locally in
// /var/log/xros/crash/.  If the user has opted in (telemetry consent), the
// CrashReporter will attempt to upload reports to the Aquesa diagnostics backend.
//
// Privacy guarantees:
//   • No PII (Personally Identifiable Information) is collected.
//   • No camera frames, microphone audio, or user content is included.
//   • Upload only occurs when the user has explicitly given consent.
//   • Users can delete all local crash reports at any time via Settings.

#pragma once
#include <string>
#include <vector>
#include <functional>

namespace xros {
namespace services {

// ─── Crash Report ──────────────────────────────────────────────────────────
struct CrashReport {
    std::string reportId;       ///< UUID string
    std::string timestamp;      ///< ISO-8601 UTC
    std::string xrosVersion;    ///< e.g. "1.0.0"
    std::string buildTarget;    ///< e.g. "aarch64-linux-gnu"
    int         signum{0};
    std::string signalName;     ///< e.g. "SIGSEGV"
    std::string logFilePath;
    std::string stackTrace;
    bool        uploaded{false};
};

using CrashReportCallback = std::function<void(const CrashReport&, bool uploadSuccess)>;

// ─── CrashReporter ─────────────────────────────────────────────────────────
class CrashReporter {
public:
    static CrashReporter& get();

    bool initialize(const std::string& logDir = "/var/log/xros/crash");
    void shutdown();

    // ── Consent ─────────────────────────────────────────────────────────────
    /// Enable or disable telemetry upload. Off by default.
    void setTelemetryConsent(bool enabled);
    bool telemetryConsentEnabled() const;

    // ── Collection ──────────────────────────────────────────────────────────
    /// Scan logDir for unprocessed crash logs and convert to CrashReport objects.
    std::vector<CrashReport> collectPendingReports();

    /// Process and (if consent given) upload all pending reports.
    void processPendingReports(CrashReportCallback cb = nullptr);

    // ── Manual reporting ────────────────────────────────────────────────────
    /// Submit a manually-created report (e.g. from service watchdog).
    void submitReport(const CrashReport& report, CrashReportCallback cb = nullptr);

    // ── Local management ────────────────────────────────────────────────────
    /// Delete all local crash log files and report records.
    bool deleteAllReports();

    std::string reportDirectory() const;
    size_t      pendingReportCount() const;

    // ── Diagnostics ─────────────────────────────────────────────────────────
    std::string generateJsonReport(const CrashReport& report) const;

private:
    CrashReporter();
    ~CrashReporter();

    struct Impl;
    Impl* m_impl{nullptr};
};

} // namespace services
} // namespace xros
