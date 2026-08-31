// XROS OOBE Manager — Phase 5: First-Boot Welcome Wizard
// Aquesa XROS — Spatial Operating System
//
// OOBEManager handles the first-time user setup experience rendered as an
// RmlUi overlay inside the shell. It is displayed once when the device boots
// for the first time (SettingsManager key "oobe.completed" == "false").
//
// OOBE Flow:
//   Page 1: Welcome to XROS
//   Page 2: Language & Region
//   Page 3: Network (Wi-Fi setup placeholder)
//   Page 4: Privacy & Camera / Microphone consent
//   Page 5: AI preferences (UNI AI on/off, telemetry consent)
//   Page 6: "You're all set!" → marks oobe.completed = true → closes wizard

#pragma once
#include <string>
#include <functional>

namespace xros {

// Forward declare to avoid a full RmlUi include here.
namespace RmlContext { class Context; }

class OOBEManager {
public:
    static OOBEManager& get();

    /// Returns true when the first-boot wizard still needs to be shown.
    bool needsOOBE() const;

    /// Marks OOBE as completed and persists the flag via SettingsManager.
    void markCompleted();

    /// Show the OOBE overlay (call once after UIManager is ready).
    void show();

    /// Hide / dismiss the overlay.
    void hide();

    /// Returns true while the OOBE overlay is visible.
    bool isVisible() const;

    /// Advance to the next page (called by UI button handlers).
    void nextPage();

    /// Go back to the previous page.
    void prevPage();

    /// Current page index (0-based).
    int currentPage() const;

    /// Total number of pages.
    int totalPages() const;

    /// Called by UIManager every frame to update OOBE state.
    void update(float dt);

    /// Called when user confirms a choice on a page.
    /// @param key    Setting key (e.g. "oobe.language")
    /// @param value  User's selected value
    void onUserChoice(const std::string& key, const std::string& value);

    /// Callback invoked when OOBE is fully completed.
    void setOnCompletedCallback(std::function<void()> cb);

private:
    OOBEManager();
    ~OOBEManager();

    struct Impl;
    Impl* m_impl{nullptr};
};

} // namespace xros
