#pragma once

#include "xros/ai/ai_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <cstdint>

// ============================================================
//  UNI AI — Context Engine
//  Aggregates live OS system state into a privacy-filtered
//  context snapshot used to enrich AI requests.
// ============================================================

namespace xros {
namespace ai {

// ----------------------------------------------------------
// Structured context types — only well-typed fields leak
// to AI backends, not raw arbitrary system state.
// ----------------------------------------------------------

struct DeviceContext {
    std::string deviceId;
    std::string platformName;
    int batteryPercent = 100;
    float cpuTemperature = 0.0f;
    bool thermalThrottling = false;
    uint64_t uptimeMs = 0;
};

struct NetworkContext {
    bool connected = false;
    std::string ipAddress;
    std::string interfaceName;
};

struct SessionContext {
    std::string userId;
    std::string sessionId;
    std::string systemState;          // e.g., "ACTIVE"
    uint64_t sessionAgeMs = 0;
};

struct ApplicationContext {
    std::vector<std::string> activeAppIds;
    std::string focusedAppId;
};

struct SpatialContext {
    std::vector<std::string> activeWindowIds;
    float headPitch = 0.0f;           // IMU head orientation
    float headYaw = 0.0f;
    float headRoll = 0.0f;
};

struct TemporalContext {
    std::string localTimeStr;         // "HH:MM:SS"
    std::string dateStr;              // "YYYY-MM-DD"
    uint64_t timestampMs = 0;
};

// Aggregated snapshot
struct SystemContextSnapshot {
    DeviceContext device;
    NetworkContext network;
    SessionContext session;
    ApplicationContext apps;
    SpatialContext spatial;
    TemporalContext temporal;
};

// ----------------------------------------------------------
// Context Engine
// ----------------------------------------------------------
class ContextEngine {
public:
    static ContextEngine& get();

    // Capture a live snapshot from XROS services
    SystemContextSnapshot captureSnapshot() const;

    // Build a formatted text prompt preamble for AI requests
    // privacyPolicy controls which fields are included
    std::string buildContextPrompt(PrivacyPolicy policy) const;

    // Individual section builders (exposed for testing)
    std::string buildDeviceSection(const DeviceContext& d, PrivacyPolicy p) const;
    std::string buildNetworkSection(const NetworkContext& n, PrivacyPolicy p) const;
    std::string buildSessionSection(const SessionContext& s, PrivacyPolicy p) const;
    std::string buildSpatialSection(const SpatialContext& sp) const;
    std::string buildTemporalSection(const TemporalContext& t) const;

private:
    ContextEngine() = default;
    mutable std::mutex m_mutex;
};

} // namespace ai
} // namespace xros
