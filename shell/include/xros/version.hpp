// XROS Platform Version Header
// Aquesa XROS — Spatial Operating System
// © Aquesa Inc. All rights reserved.
//
// This header defines the canonical version constants for the XROS platform,
// the HAL, the System Services layer, the Application Runtime SDK, the UNI AI
// platform, and the UI framework.  Application code should test these constants
// to perform compile-time feature detection and backward-compatibility guards.
//
// Versioning scheme:  MAJOR.MINOR.PATCH
//   MAJOR — incompatible API changes / new platform generation
//   MINOR — new backwards-compatible features
//   PATCH — bug fixes / no API change

#pragma once
#include <cstdint>
#include <string>

namespace xros {
namespace version {

// ─── Platform ──────────────────────────────────────────────────────────────
constexpr uint32_t XROS_VERSION_MAJOR = 1;
constexpr uint32_t XROS_VERSION_MINOR = 0;
constexpr uint32_t XROS_VERSION_PATCH = 0;
constexpr const char* XROS_VERSION_STRING = "1.0.0";
constexpr const char* XROS_CODENAME        = "Aquesa";
constexpr const char* XROS_BUILD_TARGET    = "aarch64-linux-gnu"; // ARM64 / Orange Pi 5

// Packed integer: 0xMMmmPP  (Major, minor, patch each 1 byte)
constexpr uint32_t XROS_VERSION_CODE =
    (XROS_VERSION_MAJOR << 16) |
    (XROS_VERSION_MINOR <<  8) |
    (XROS_VERSION_PATCH);

// ─── HAL API ───────────────────────────────────────────────────────────────
constexpr uint32_t HAL_API_MAJOR   = 1;
constexpr uint32_t HAL_API_MINOR   = 0;
constexpr const char* HAL_API_VERSION = "1.0";

// ─── System Services API ───────────────────────────────────────────────────
constexpr uint32_t SERVICES_API_MAJOR   = 1;
constexpr uint32_t SERVICES_API_MINOR   = 0;
constexpr const char* SERVICES_API_VERSION = "1.0";

// ─── SDK / Application Runtime API ────────────────────────────────────────
// Applications link against this API version. The runtime maintains
// backward compatibility within the same MAJOR version.
constexpr uint32_t SDK_API_MAJOR   = 1;
constexpr uint32_t SDK_API_MINOR   = 0;
constexpr const char* SDK_API_VERSION = "1.0";

// ─── UNI AI Platform API ───────────────────────────────────────────────────
constexpr uint32_t AI_API_MAJOR   = 1;
constexpr uint32_t AI_API_MINOR   = 0;
constexpr const char* AI_API_VERSION = "1.0";

// ─── UI Framework API ─────────────────────────────────────────────────────
constexpr const char* UI_FRAMEWORK_VERSION = "1.0";
constexpr const char* UI_FRAMEWORK_NAME    = "RmlUi/bgfx";

// ─── .xrapp Package Format ────────────────────────────────────────────────
// Increment when the .xrapp manifest schema changes in an incompatible way.
constexpr uint32_t XRAPP_FORMAT_VERSION = 1;

// ─── Helper ───────────────────────────────────────────────────────────────
/// Returns a single human-readable version banner string.
inline std::string banner() {
    return std::string("Aquesa XROS ") + XROS_VERSION_STRING +
           " (\"" + XROS_CODENAME + "\") — "
           "HAL v" + HAL_API_VERSION +
           " | SDK v" + SDK_API_VERSION +
           " | AI v" + AI_API_VERSION;
}

/// Compile-time check: returns true when the running platform version is
/// at least (major, minor).
constexpr bool atLeast(uint32_t major, uint32_t minor = 0) {
    if (XROS_VERSION_MAJOR > major) return true;
    if (XROS_VERSION_MAJOR < major) return false;
    return XROS_VERSION_MINOR >= minor;
}

} // namespace version
} // namespace xros
