#include "xros/runtime/spatial_compositor.hpp"
#include "xros/hal/logger.hpp"
#include <algorithm>

namespace xros {
namespace runtime {

SpatialCompositor& SpatialCompositor::get() {
    static SpatialCompositor instance;
    return instance;
}

void SpatialCompositor::initialize() {
    hal::Logger::get().info("SpatialCompositor", "Spatial Compositor initialized.");
}

void SpatialCompositor::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_windows.clear();
    hal::Logger::get().info("SpatialCompositor", "Spatial Compositor shutdown.");
}

SpatialWindow SpatialCompositor::createWindow(const std::string& appId, float width, float height) {
    std::lock_guard<std::mutex> lock(m_mutex);
    SpatialWindow w;
    w.windowId = "win_" + std::to_string(m_nextWindowId++);
    w.appId = appId;
    w.width = width;
    w.height = height;
    w.posX = (m_windows.size() * 0.4f) - 0.4f; // stagger windows horizontally
    w.posY = 0.0f;
    w.posZ = -2.0f;
    w.isFocused = (m_windows.empty());
    w.isVisible = true;

    if (w.isFocused) {
        m_focusedWindowId = w.windowId;
    }

    m_windows.push_back(w);
    hal::Logger::get().info("SpatialCompositor", "Created spatial window: " + w.windowId + " for app: " + appId);
    return w;
}

bool SpatialCompositor::setWindowPosition(const std::string& windowId, float x, float y, float z) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& w : m_windows) {
        if (w.windowId == windowId) {
            w.posX = x; w.posY = y; w.posZ = z;
            return true;
        }
    }
    return false;
}

bool SpatialCompositor::setFocusedWindow(const std::string& windowId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_focusedWindowId = windowId;
    for (auto& w : m_windows) {
        w.isFocused = (w.windowId == windowId);
    }
    return true;
}

void SpatialCompositor::compositeFrame(uint32_t viewId) {
    // Sort windows by depth (posZ ascending: back-to-front rendering)
    std::vector<SpatialWindow> renderList;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        renderList = m_windows;
    }

    std::sort(renderList.begin(), renderList.end(), [](const SpatialWindow& a, const SpatialWindow& b) {
        return a.posZ < b.posZ;
    });

    // Execute application updates & rendering pass for active spatial windows
    AppLifecycleManager::get().renderAllApps();
}

std::vector<SpatialWindow> SpatialCompositor::getActiveWindows() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_windows;
}

} // namespace runtime
} // namespace xros
