// XROS OOBE Manager Implementation
// Aquesa XROS — Spatial Operating System

#include "oobe_manager.h"
#include "xros/services/settings_manager.hpp"
#include "xros/hal/logger.hpp"

#include <functional>
#include <string>
#include <vector>
#include <atomic>

namespace xros {

static const int OOBE_TOTAL_PAGES = 6;

static const std::vector<std::string> OOBE_PAGE_TITLES = {
    "Welcome to XROS",
    "Language & Region",
    "Network Setup",
    "Privacy & Permissions",
    "UNI AI Preferences",
    "You're All Set!"
};

struct OOBEManager::Impl {
    std::atomic<bool>         visible{false};
    std::atomic<int>          page{0};
    std::function<void()>     onCompleted;
    bool                      completed{false};
};

// ─── Singleton ─────────────────────────────────────────────────────────────
OOBEManager& OOBEManager::get() {
    static OOBEManager instance;
    return instance;
}

OOBEManager::OOBEManager()  : m_impl(new Impl) {}
OOBEManager::~OOBEManager() { delete m_impl; }

// ─── OOBE check ────────────────────────────────────────────────────────────
bool OOBEManager::needsOOBE() const {
    auto& settings = services::SettingsManager::get();
    std::string val = settings.getSetting("oobe.completed");
    // If key not set or explicitly "false" → show OOBE
    return (val.empty() || val == "false");
}

void OOBEManager::markCompleted() {
    services::SettingsManager::get().setSetting("oobe.completed", "true");
    m_impl->completed = true;
    hal::Logger::get().info("OOBEManager", "OOBE marked completed.");
}

// ─── Visibility ────────────────────────────────────────────────────────────
void OOBEManager::show() {
    m_impl->page.store(0);
    m_impl->visible.store(true);
    hal::Logger::get().info("OOBEManager",
        "Showing OOBE — Page 0: " + OOBE_PAGE_TITLES[0]);
}

void OOBEManager::hide() {
    m_impl->visible.store(false);
    hal::Logger::get().info("OOBEManager", "OOBE hidden.");
}

bool OOBEManager::isVisible() const { return m_impl->visible.load(); }

// ─── Navigation ────────────────────────────────────────────────────────────
void OOBEManager::nextPage() {
    int next = m_impl->page.load() + 1;
    if (next >= OOBE_TOTAL_PAGES) {
        // Last page confirmed → complete OOBE
        markCompleted();
        hide();
        if (m_impl->onCompleted) m_impl->onCompleted();
        hal::Logger::get().info("OOBEManager", "OOBE completed. Welcome to XROS!");
        return;
    }
    m_impl->page.store(next);
    hal::Logger::get().info("OOBEManager",
        "OOBE page → " + std::to_string(next) + ": " + OOBE_PAGE_TITLES[(size_t)next]);
}

void OOBEManager::prevPage() {
    int prev = m_impl->page.load() - 1;
    if (prev < 0) prev = 0;
    m_impl->page.store(prev);
    hal::Logger::get().info("OOBEManager",
        "OOBE page ← " + std::to_string(prev) + ": " + OOBE_PAGE_TITLES[(size_t)prev]);
}

int OOBEManager::currentPage()  const { return m_impl->page.load(); }
int OOBEManager::totalPages()   const { return OOBE_TOTAL_PAGES; }

// ─── Update ────────────────────────────────────────────────────────────────
void OOBEManager::update(float /*dt*/) {
    // Reserved for animated transitions between pages
}

// ─── User choices ──────────────────────────────────────────────────────────
void OOBEManager::onUserChoice(const std::string& key, const std::string& value) {
    services::SettingsManager::get().setSetting(key, value);
    hal::Logger::get().info("OOBEManager",
        "User set preference: " + key + " = " + value);
}

void OOBEManager::setOnCompletedCallback(std::function<void()> cb) {
    m_impl->onCompleted = cb;
}

} // namespace xros
