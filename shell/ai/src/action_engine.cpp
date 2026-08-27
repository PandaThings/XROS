#include "xros/ai/action_engine.hpp"
#include "xros/services/services.hpp"
#include "xros/services/notification_manager.hpp"
#include "xros/services/permission_manager.hpp"
#include "xros/services/settings_manager.hpp"
#include "xros/services/resource_manager.hpp"
#include "xros/hal/device_manager.hpp"
#include "xros/hal/logger.hpp"
#include "xros/runtime/app_lifecycle_manager.hpp"
#include <chrono>
#include <sstream>
#include <ctime>

namespace xros {
namespace ai {

ActionEngine& ActionEngine::get() {
    static ActionEngine instance;
    return instance;
}

void ActionEngine::initialize() {
    m_initialized = true;
    hal::Logger::get().info("UNI-ActionEngine", "Action Engine initialized.");
}

bool ActionEngine::checkPermission(const std::string& toolId,
                                    const std::string& appId) const {
    const auto* tool = ToolRegistry::get().getTool(toolId);
    if (!tool) return false;

    std::string checkApp = appId.empty() ? "com.aquesa.shell" : appId;
    auto& permMgr = services::PermissionManager::get();

    for (const auto& perm : tool->requiredPermissions) {
        if (perm == "Camera") {
            if (permMgr.checkPermission(checkApp, services::PermissionScope::Camera) != services::PermissionState::Granted)
                return false;
        }
        if (perm == "SystemControl") {
            if (permMgr.checkPermission(checkApp, services::PermissionScope::SystemControl) != services::PermissionState::Granted)
                return false;
        }
    }
    return true;
}

ActionResult ActionEngine::execute(const ActionIntent& intent, const std::string& appId) {
    auto start = std::chrono::steady_clock::now();

    ActionResult result;
    result.type = intent.type;

    // Find the tool for this action type
    const auto* tool = ToolRegistry::get().getToolForAction(intent.type);
    if (tool) {
        result.actionId = tool->toolId;

        // Permission check
        if (!checkPermission(tool->toolId, appId)) {
            result.success = false;
            result.permissionDenied = true;
            result.errorMessage = "Permission denied for tool: " + tool->toolId;
            hal::Logger::get().info("UNI-ActionEngine",
                "Permission denied: " + tool->toolId + " for app: " + appId);
            return result;
        }
    }

    // Dispatch to specific handler
    switch (intent.type) {
        case ActionType::LaunchApp:
            result = handleLaunchApp(intent, appId); break;
        case ActionType::TerminateApp:
            result = handleTerminateApp(intent, appId); break;
        case ActionType::ChangeSetting:
        case ActionType::SetBrightness:
            result = handleChangeSetting(intent, appId); break;
        case ActionType::PushNotification:
            result = handlePushNotification(intent, appId); break;
        case ActionType::QuerySystemResource:
            result = handleQuerySystemResource(intent, appId); break;
        case ActionType::QueryHardwareStatus:
            result = handleQueryHardwareStatus(intent, appId); break;
        case ActionType::AdjustSpatialWindow:
            result = handleAdjustSpatialWindow(intent, appId); break;
        default:
            result.success = false;
            result.errorMessage = "Unknown or unhandled action type.";
    }

    auto end = std::chrono::steady_clock::now();
    result.executionMs = static_cast<float>(
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());

    hal::Logger::get().info("UNI-ActionEngine",
        "Action " + result.actionId + " | success=" + (result.success ? "YES" : "NO") +
        " | " + std::to_string(static_cast<int>(result.executionMs)) + "ms");

    return result;
}

std::vector<ActionResult> ActionEngine::executeBatch(
    const std::vector<ActionIntent>& intents, const std::string& appId) {
    std::vector<ActionResult> results;
    for (const auto& intent : intents) {
        results.push_back(execute(intent, appId));
    }
    return results;
}

// ── Individual Handlers ────────────────────────────────────

ActionResult ActionEngine::handleLaunchApp(
    const ActionIntent& intent, const std::string& /*appId*/) {
    ActionResult result;
    result.actionId = "launch_app";
    result.type = ActionType::LaunchApp;

    if (intent.targetId.empty()) {
        result.success = false;
        result.errorMessage = "No app ID specified for LaunchApp.";
        return result;
    }

    // ─ Calls into XROS AppLifecycleManager — not directly into hardware ─
    bool launched = runtime::AppLifecycleManager::get().launchApp(intent.targetId);
    result.success = launched;
    result.resultData = launched ?
        "Application launched: " + intent.targetId :
        "Failed to launch: " + intent.targetId;
    return result;
}

ActionResult ActionEngine::handleTerminateApp(
    const ActionIntent& intent, const std::string& /*appId*/) {
    ActionResult result;
    result.actionId = "terminate_app";
    result.type = ActionType::TerminateApp;

    runtime::AppLifecycleManager::get().terminateApp(intent.targetId);
    result.success = true;
    result.resultData = "Application terminated: " + intent.targetId;
    return result;
}

ActionResult ActionEngine::handleChangeSetting(
    const ActionIntent& intent, const std::string& /*appId*/) {
    ActionResult result;
    result.actionId = "change_setting";
    result.type = ActionType::ChangeSetting;

    if (intent.targetId.empty()) {
        result.success = false;
        result.errorMessage = "No setting key specified.";
        return result;
    }

    // Brightness helper
    if (intent.type == ActionType::SetBrightness || intent.targetId == "display.brightness") {
        std::string val = intent.parameter.empty() ? "medium" : intent.parameter;
        services::SettingsManager::get().setString("display.brightness", val);
        result.success = true;
        result.resultData = "Brightness set to: " + val;
    } else {
        services::SettingsManager::get().setString(intent.targetId, intent.parameter);
        result.success = true;
        result.resultData = "Setting updated: " + intent.targetId + " = " + intent.parameter;
    }

    return result;
}

ActionResult ActionEngine::handlePushNotification(
    const ActionIntent& intent, const std::string& /*appId*/) {
    ActionResult result;
    result.actionId = "push_notification";
    result.type = ActionType::PushNotification;

    services::NotificationManager::get().pushNotification(
        "UNI AI",
        intent.targetId.empty() ? "Notification" : intent.targetId,
        intent.parameter,
        services::NotificationPriority::Normal
    );

    result.success = true;
    result.resultData = "Notification pushed.";
    return result;
}

ActionResult ActionEngine::handleQuerySystemResource(
    const ActionIntent& intent, const std::string& /*appId*/) {
    ActionResult result;
    result.actionId = "query_battery";
    result.type = ActionType::QuerySystemResource;

    if (intent.targetId == "battery") {
        auto* powerSvc = hal::DeviceManager::get().getPowerService();
        if (powerSvc) {
            int pct = powerSvc->getBatteryPercentage();
            result.resultData = "Battery: " + std::to_string(pct) + "%";
            result.success = true;
        } else {
            result.errorMessage = "Power service unavailable.";
        }
    } else if (intent.targetId == "time") {
        std::time_t t = std::time(nullptr);
        char buf[32];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
        result.resultData = std::string("Time: ") + buf;
        result.success = true;
    } else {
        result.resultData = "Unknown resource: " + intent.targetId;
        result.success = false;
    }

    return result;
}

ActionResult ActionEngine::handleQueryHardwareStatus(
    const ActionIntent& intent, const std::string& /*appId*/) {
    ActionResult result;
    result.actionId = "query_hardware_status";
    result.type = ActionType::QueryHardwareStatus;

    auto* powerSvc = hal::DeviceManager::get().getPowerService();
    if (powerSvc) {
        float temp = powerSvc->getCpuTemperature();
        bool throttling = (temp > 80.0f);
        std::ostringstream oss;
        oss << "CPU: " << static_cast<int>(temp) << "°C";
        if (throttling) oss << " [THROTTLING]";
        result.resultData = oss.str();
        result.success = true;
    } else {
        result.errorMessage = "Power service unavailable.";
    }

    return result;
}

ActionResult ActionEngine::handleAdjustSpatialWindow(
    const ActionIntent& intent, const std::string& /*appId*/) {
    ActionResult result;
    result.actionId = "adjust_spatial_window";
    result.type = ActionType::AdjustSpatialWindow;
    // Spatial window management is owned by SpatialCompositor
    result.success = true;
    result.resultData = "Spatial window adjustment queued for: " + intent.targetId +
                        " action: " + intent.parameter;
    return result;
}

} // namespace ai
} // namespace xros
