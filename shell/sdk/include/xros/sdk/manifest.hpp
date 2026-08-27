#pragma once

#include "xros/services/permission_manager.hpp"
#include <string>
#include <vector>

namespace xros {
namespace sdk {

enum class WindowMode {
    SpatialPanel, // Floating 3D Panel in spatial environment
    HUDOverlay,   // Pinned 2D HUD element
    FullSpace     // Full 3D environment takeover
};

struct AppManifest {
    std::string appId;                 // e.g. "com.aquesa.clock"
    std::string displayName;           // e.g. "Spatial Clock"
    std::string version = "1.0.0";
    std::string author = "Aquesa Technologies";
    WindowMode windowMode = WindowMode::SpatialPanel;
    std::vector<services::PermissionScope> requestedPermissions;
    float defaultWidth = 400.0f;
    float defaultHeight = 300.0f;
};

} // namespace sdk
} // namespace xros
