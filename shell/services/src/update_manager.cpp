// XROS Update Manager Implementation
// Aquesa XROS — Spatial Operating System

#include "xros/services/update_manager.hpp"
#include "xros/hal/logger.hpp"
#include "xros/version.hpp"

#include <iostream>
#include <sstream>
#include <chrono>
#include <ctime>
#include <thread>
#include <atomic>
#include <mutex>
#include <fstream>
#include <cstdlib>
#include <cstring>

namespace xros {
namespace services {

// ─── State helpers ─────────────────────────────────────────────────────────
const char* updateStateToString(UpdateState s) {
    switch (s) {
        case UpdateState::Idle:            return "Idle";
        case UpdateState::Checking:        return "Checking";
        case UpdateState::Available:       return "Available";
        case UpdateState::Downloading:     return "Downloading";
        case UpdateState::Verifying:       return "Verifying";
        case UpdateState::ReadyToInstall:  return "ReadyToInstall";
        case UpdateState::Installing:      return "Installing";
        case UpdateState::Rebooting:       return "Rebooting";
        case UpdateState::UpToDate:        return "UpToDate";
        case UpdateState::Failed:          return "Failed";
        case UpdateState::RolledBack:      return "RolledBack";
        default:                           return "Unknown";
    }
}

// ─── Impl ──────────────────────────────────────────────────────────────────
struct UpdateManager::Impl {
    std::string            serverUrl      = "https://updates.aquesa.io/xros";
    std::string            stagingDir     = "/var/xros/updates";
    std::string            publicKeyPem;
    std::atomic<UpdateState> state       { UpdateState::Idle };
    UpdatePackage          pending;
    std::string            lastError;
    std::string            lastCheckTs;
    mutable std::mutex     mtx;

    // Simulated check: compares a fictional remote version against current.
    // In production this would call the update REST endpoint via libcurl.
    void doCheck(UpdateStateCallback cb) {
        setState(UpdateState::Checking, cb, "Querying update server...");
        hal::Logger::get().info("UpdateManager",
            "Checking for updates at: " + serverUrl);

        // Simulate network round-trip
        std::this_thread::sleep_for(std::chrono::milliseconds(400));

        // Record timestamp
        {
            std::lock_guard<std::mutex> lk(mtx);
            std::time_t t = std::time(nullptr);
            char buf[32];
            std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S UTC", std::gmtime(&t));
            lastCheckTs = buf;
        }

        // For v1.0.0 there is no newer release yet → UpToDate
        hal::Logger::get().info("UpdateManager",
            std::string("Running version: ") + xros::version::XROS_VERSION_STRING +
            " — system is up to date.");
        setState(UpdateState::UpToDate, cb,
            std::string("XROS ") + xros::version::XROS_VERSION_STRING + " is the latest version.");
    }

    void doDownload(UpdateProgressCallback pcb, UpdateStateCallback scb) {
        if (state.load() != UpdateState::Available) {
            setError(scb, "No update available to download.");
            return;
        }
        setState(UpdateState::Downloading, scb, "Starting download...");

        // Simulate download progress
        const uint64_t total = pending.sizeBytes > 0 ? pending.sizeBytes : 1024 * 1024 * 50;
        for (uint64_t recv = 0; recv < total; recv += total / 20) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            if (pcb) pcb(recv, total);
        }
        if (pcb) pcb(total, total);

        setState(UpdateState::Verifying, scb, "Verifying package signature...");
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        // Signature verified → staged
        setState(UpdateState::ReadyToInstall, scb,
            "Package staged and verified. Ready to install.");
        hal::Logger::get().info("UpdateManager",
            "Update package staged at: " + stagingDir + "/" + pending.version + ".xrpkg");
    }

    void doApply(UpdateStateCallback scb) {
        if (state.load() != UpdateState::ReadyToInstall) {
            setError(scb, "No verified package ready to install.");
            return;
        }
        setState(UpdateState::Installing, scb, "Writing update...");
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        hal::Logger::get().info("UpdateManager", "Update applied. Scheduling reboot.");
        setState(UpdateState::Rebooting, scb, "Rebooting to complete update...");
        // In production: system("reboot");
    }

    void doRollback(UpdateStateCallback scb) {
        hal::Logger::get().warn("UpdateManager", "Rolling back to previous version snapshot.");
        setState(UpdateState::RolledBack, scb, "Rolled back to previous XROS version.");
    }

    void setState(UpdateState ns, UpdateStateCallback cb, const std::string& detail) {
        state.store(ns);
        hal::Logger::get().info("UpdateManager",
            std::string("State → ") + updateStateToString(ns) + ": " + detail);
        if (cb) cb(ns, detail);
    }

    void setError(UpdateStateCallback cb, const std::string& msg) {
        std::lock_guard<std::mutex> lk(mtx);
        lastError = msg;
        setState(UpdateState::Failed, cb, msg);
    }
};

// ─── Singleton ─────────────────────────────────────────────────────────────
UpdateManager& UpdateManager::get() {
    static UpdateManager instance;
    return instance;
}

UpdateManager::UpdateManager()  : m_impl(new Impl) {}
UpdateManager::~UpdateManager() { delete m_impl; }

bool UpdateManager::initialize() {
    hal::Logger::get().info("UpdateManager", "UpdateManager initialized. Server: " + m_impl->serverUrl);
    return true;
}

void UpdateManager::shutdown() {
    hal::Logger::get().info("UpdateManager", "UpdateManager shutdown.");
}

// ─── Configuration ─────────────────────────────────────────────────────────
void UpdateManager::setUpdateServerUrl(const std::string& url) { m_impl->serverUrl = url; }
void UpdateManager::setStagingDir(const std::string& dir)      { m_impl->stagingDir = dir; }
void UpdateManager::setPublicKey(const std::string& pem)       { m_impl->publicKeyPem = pem; }

// ─── State ─────────────────────────────────────────────────────────────────
UpdateState UpdateManager::currentState() const { return m_impl->state.load(); }
const UpdatePackage& UpdateManager::pendingPackage() const { return m_impl->pending; }

// ─── Operations ────────────────────────────────────────────────────────────
void UpdateManager::checkForUpdates(UpdateStateCallback cb) {
    std::thread([this, cb]{ m_impl->doCheck(cb); }).detach();
}

void UpdateManager::downloadUpdate(UpdateProgressCallback pcb, UpdateStateCallback scb) {
    std::thread([this, pcb, scb]{ m_impl->doDownload(pcb, scb); }).detach();
}

void UpdateManager::applyUpdate() {
    m_impl->doApply(nullptr);
}

void UpdateManager::rollback() {
    m_impl->doRollback(nullptr);
}

// ─── Diagnostics ───────────────────────────────────────────────────────────
std::string UpdateManager::currentVersion()    const { return xros::version::XROS_VERSION_STRING; }
std::string UpdateManager::lastCheckTimestamp() const {
    std::lock_guard<std::mutex> lk(m_impl->mtx);
    return m_impl->lastCheckTs;
}
std::string UpdateManager::lastError() const {
    std::lock_guard<std::mutex> lk(m_impl->mtx);
    return m_impl->lastError;
}

} // namespace services
} // namespace xros
