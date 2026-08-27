#include "xros/ai/context_engine.hpp"
#include "xros/hal/device_manager.hpp"
#include "xros/services/services.hpp"
#include "xros/services/resource_manager.hpp"
#include "xros/services/session_manager.hpp"
#include "xros/services/state_manager.hpp"
#include "xros/services/identity_manager.hpp"
#include <chrono>
#include <ctime>
#include <sstream>

namespace xros {
namespace ai {

ContextEngine& ContextEngine::get() {
    static ContextEngine instance;
    return instance;
}

SystemContextSnapshot ContextEngine::captureSnapshot() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    SystemContextSnapshot snap;

    // ── Device Context ────────────────────────────────────
    snap.device.deviceId = services::IdentityManager::get().getDeviceId();
    snap.device.platformName = "xros-aarch64";

    auto* powerSvc = hal::DeviceManager::get().getPowerService();
    if (powerSvc) {
        snap.device.batteryPercent = powerSvc->getBatteryPercentage();
        snap.device.cpuTemperature = powerSvc->getCpuTemperature();
        snap.device.thermalThrottling = (snap.device.cpuTemperature > 80.0f);
    }

    auto* timeSvc = hal::DeviceManager::get().getTimeService();
    if (timeSvc) {
        snap.device.uptimeMs = timeSvc->getMonotonicTimeMs();
    }

    // ── Network Context ───────────────────────────────────
    auto* netSvc = hal::DeviceManager::get().getNetworkService();
    if (netSvc) {
        auto netState = netSvc->getNetworkState();
        snap.network.connected = netState.isConnected;
        snap.network.ipAddress = netState.ipAddress;
        snap.network.interfaceName = netState.interfaceName;
    }

    // ── Session Context ───────────────────────────────────
    snap.session.systemState = services::SystemStateManager::get().getStateString();
    snap.session.userId = services::SessionManager::get().getActiveUser().userId;
    snap.session.sessionId = "session_active";

    // ── Temporal Context ──────────────────────────────────
    std::time_t now = std::time(nullptr);
    char timeBuf[32], dateBuf[32];
    std::strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", std::localtime(&now));
    std::strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d", std::localtime(&now));
    snap.temporal.localTimeStr = timeBuf;
    snap.temporal.dateStr = dateBuf;
    snap.temporal.timestampMs = static_cast<uint64_t>(now) * 1000;

    return snap;
}

std::string ContextEngine::buildContextPrompt(PrivacyPolicy policy) const {
    SystemContextSnapshot snap = captureSnapshot();
    std::ostringstream oss;

    oss << "[XROS System Context]\n";
    oss << buildTemporalSection(snap.temporal) << "\n";

    // DeviceOnly: no device ID or network in prompt
    if (policy != PrivacyPolicy::DeviceOnly) {
        oss << buildDeviceSection(snap.device, policy) << "\n";
        oss << buildNetworkSection(snap.network, policy) << "\n";
    }

    // Session info only for standard/public
    if (policy == PrivacyPolicy::Standard || policy == PrivacyPolicy::Public) {
        oss << buildSessionSection(snap.session, policy) << "\n";
    }

    return oss.str();
}

std::string ContextEngine::buildDeviceSection(
    const DeviceContext& d, PrivacyPolicy p) const {
    std::ostringstream oss;
    oss << "Device: " << d.platformName;
    oss << " | Battery: " << d.batteryPercent << "%";
    oss << " | CPU Temp: " << static_cast<int>(d.cpuTemperature) << "°C";
    if (d.thermalThrottling) oss << " [THROTTLING]";
    // Device ID only for standard/public
    if (p == PrivacyPolicy::Standard || p == PrivacyPolicy::Public) {
        oss << " | DeviceID: " << d.deviceId.substr(0, 8) << "...";
    }
    return oss.str();
}

std::string ContextEngine::buildNetworkSection(
    const NetworkContext& n, PrivacyPolicy /*p*/) const {
    std::ostringstream oss;
    oss << "Network: " << (n.connected ? "CONNECTED" : "OFFLINE");
    if (n.connected && !n.ipAddress.empty()) {
        oss << " (" << n.interfaceName << ")";
    }
    return oss.str();
}

std::string ContextEngine::buildSessionSection(
    const SessionContext& s, PrivacyPolicy /*p*/) const {
    std::ostringstream oss;
    oss << "State: " << s.systemState;
    if (!s.userId.empty()) {
        oss << " | User: " << s.userId;
    }
    return oss.str();
}

std::string ContextEngine::buildSpatialSection(const SpatialContext& sp) const {
    std::ostringstream oss;
    oss << "Head orientation: yaw=" << static_cast<int>(sp.headYaw)
        << " pitch=" << static_cast<int>(sp.headPitch)
        << " roll=" << static_cast<int>(sp.headRoll);
    return oss.str();
}

std::string ContextEngine::buildTemporalSection(const TemporalContext& t) const {
    return "Time: " + t.dateStr + " " + t.localTimeStr;
}

} // namespace ai
} // namespace xros
