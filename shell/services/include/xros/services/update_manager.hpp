// XROS Update Manager — Phase 7: Production / OTA
// Aquesa XROS — Spatial Operating System
//
// The UpdateManager is an XROS system service responsible for:
//   1. Checking a remote update endpoint for a newer XROS version.
//   2. Downloading the signed update package to a staging partition.
//   3. Verifying the package signature before applying.
//   4. Applying the update atomically (with a rollback snapshot).
//   5. Emitting lifecycle events on the EventBus.
//
// The service integrates with ServiceManager (Phase 2) and uses the
// EventBus to publish UpdateState transitions to all subscribers.

#pragma once
#include <string>
#include <functional>
#include <cstdint>

namespace xros {
namespace services {

// ─── Update States ─────────────────────────────────────────────────────────
enum class UpdateState {
    Idle,           ///< No pending update activity
    Checking,       ///< Querying update server
    Available,      ///< A newer version is available
    Downloading,    ///< Downloading package
    Verifying,      ///< Verifying package signature
    ReadyToInstall, ///< Package staged and verified
    Installing,     ///< Writing update to partition
    Rebooting,      ///< Triggering system reboot
    UpToDate,       ///< System is on the latest version
    Failed,         ///< An error occurred
    RolledBack,     ///< Update failed; rolled back to previous version
};

const char* updateStateToString(UpdateState s);

// ─── Update Package Descriptor ─────────────────────────────────────────────
struct UpdatePackage {
    std::string version;        ///< e.g. "1.1.0"
    std::string downloadUrl;    ///< HTTPS endpoint
    std::string sha256;         ///< Expected hash of the downloaded archive
    std::string signatureB64;   ///< Base64-encoded Ed25519 signature
    uint64_t    sizeBytes{0};
    std::string releaseNotes;
    bool        mandatory{false}; ///< If true, user cannot skip
};

// ─── Callback types ────────────────────────────────────────────────────────
using UpdateStateCallback    = std::function<void(UpdateState, const std::string& detail)>;
using UpdateProgressCallback = std::function<void(uint64_t bytesReceived, uint64_t total)>;

// ─── UpdateManager ─────────────────────────────────────────────────────────
class UpdateManager {
public:
    static UpdateManager& get();

    // IService-compatible lifecycle
    bool initialize();
    void shutdown();

    // ── Configuration ───────────────────────────────────────────────────────
    /// Set the base URL of the XROS update server.
    void setUpdateServerUrl(const std::string& url);

    /// Set directory used to stage downloaded packages (must be writable).
    void setStagingDir(const std::string& dir);

    /// Set PEM-encoded Ed25519 public key used to verify package signatures.
    void setPublicKey(const std::string& pemPublicKey);

    // ── State ───────────────────────────────────────────────────────────────
    UpdateState currentState() const;
    const UpdatePackage& pendingPackage() const;

    // ── Operations ──────────────────────────────────────────────────────────
    /// Asynchronously query the update server.
    /// Fires stateCallback with UpdateState::Available or UpToDate.
    void checkForUpdates(UpdateStateCallback stateCallback = nullptr);

    /// Begin downloading and verifying the pending package.
    /// @param progressCb  Optional progress callback.
    void downloadUpdate(UpdateProgressCallback progressCb = nullptr,
                        UpdateStateCallback    stateCb   = nullptr);

    /// Apply a verified & staged update and reboot.
    void applyUpdate();

    /// Roll back to the previous version snapshot.
    void rollback();

    // ── Diagnostics ─────────────────────────────────────────────────────────
    std::string currentVersion() const;   ///< Running OS version string
    std::string lastCheckTimestamp() const;
    std::string lastError() const;

private:
    UpdateManager();
    ~UpdateManager();

    struct Impl;
    Impl* m_impl{nullptr};
};

} // namespace services
} // namespace xros
