#pragma once

#include "xros/runtime/app_lifecycle_manager.hpp"
#include <string>
#include <vector>
#include <mutex>

namespace xros {
namespace runtime {

struct SpatialWindow {
    std::string windowId;
    std::string appId;
    float posX = 0.0f;
    float posY = 0.0f;
    float posZ = -2.0f; // depth in meters
    float width = 1.0f;  // meters
    float height = 0.75f;
    bool isFocused = false;
    bool isVisible = true;
};

class SpatialCompositor {
public:
    static SpatialCompositor& get();

    void initialize();
    void shutdown();

    SpatialWindow createWindow(const std::string& appId, float width, float height);
    bool setWindowPosition(const std::string& windowId, float x, float y, float z);
    bool setFocusedWindow(const std::string& windowId);

    void compositeFrame(uint32_t viewId);
    std::vector<SpatialWindow> getActiveWindows() const;

private:
    SpatialCompositor() = default;
    ~SpatialCompositor() = default;

    mutable std::mutex m_mutex;
    std::vector<SpatialWindow> m_windows;
    std::string m_focusedWindowId;
    uint32_t m_nextWindowId = 1;
};

} // namespace runtime
} // namespace xros
