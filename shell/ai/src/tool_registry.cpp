#include "xros/ai/tool_registry.hpp"
#include "xros/hal/logger.hpp"
#include <algorithm>

namespace xros {
namespace ai {

ToolRegistry& ToolRegistry::get() {
    static ToolRegistry instance;
    return instance;
}

void ToolRegistry::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_tools.clear();

    // ── System Query Tools (LOW risk) ─────────────────────
    registerTool({
        "query_battery", "Query Battery Level",
        "Get current device battery percentage and charging status",
        ActionType::QuerySystemResource, RiskLevel::Low, false,
        {},  // No special permission — battery is not sensitive
        {{"target", "Specify 'battery' to query battery level", false}}
    });

    registerTool({
        "query_hardware_status", "Query Hardware Status",
        "Get CPU temperature, thermal throttling state, and hardware health",
        ActionType::QueryHardwareStatus, RiskLevel::Low, false,
        {},
        {{"target", "Hardware target (cpu_temperature, gpu_temp)", false}}
    });

    // ── App Management Tools (LOW risk) ───────────────────
    registerTool({
        "launch_app", "Launch Application",
        "Open a registered XROS application by its app ID",
        ActionType::LaunchApp, RiskLevel::Low, false,
        {},
        {{"app_id", "Application bundle ID (e.g. com.aquesa.clock)", true}}
    });

    registerTool({
        "terminate_app", "Terminate Application",
        "Close a running XROS application",
        ActionType::TerminateApp, RiskLevel::Medium, false,
        {},
        {{"app_id", "Application bundle ID", true}}
    });

    registerTool({
        "pause_app", "Pause Application",
        "Pause a running XROS application",
        ActionType::PauseApp, RiskLevel::Low, false,
        {},
        {{"app_id", "Application bundle ID", true}}
    });

    registerTool({
        "resume_app", "Resume Application",
        "Resume a paused XROS application",
        ActionType::ResumeApp, RiskLevel::Low, false,
        {},
        {{"app_id", "Application bundle ID", true}}
    });

    // ── Settings Tools (MEDIUM risk) ─────────────────────
    registerTool({
        "change_setting", "Change System Setting",
        "Update a system setting value (display, audio, AI policy, etc.)",
        ActionType::ChangeSetting, RiskLevel::Medium, false,
        { "SystemControl" },
        {
            {"key", "Setting key (e.g. display.brightness)", true},
            {"value", "New value to apply", true}
        }
    });

    registerTool({
        "set_brightness", "Set Display Brightness",
        "Adjust display brightness (values: low, medium, high, max, or 0-100)",
        ActionType::SetBrightness, RiskLevel::Low, false,
        {},
        {{"level", "Brightness level or direction (increase/decrease/0-100)", true}}
    });

    // ── Notification Tool (LOW risk) ─────────────────────
    registerTool({
        "push_notification", "Push Notification",
        "Create and display a system notification",
        ActionType::PushNotification, RiskLevel::Low, false,
        {},
        {
            {"title", "Notification title", true},
            {"message", "Notification message body", true}
        }
    });

    // ── Spatial Window Tool (MEDIUM risk) ─────────────────
    registerTool({
        "adjust_spatial_window", "Adjust Spatial Window",
        "Reposition, resize, or focus an application spatial window",
        ActionType::AdjustSpatialWindow, RiskLevel::Medium, false,
        {},
        {
            {"app_id", "Target application ID", true},
            {"action", "Action: move, resize, focus, dismiss", true},
            {"value", "Position or size value", false}
        }
    });

    // ── Camera Tool (MEDIUM risk) ─────────────────────────
    registerTool({
        "capture_image", "Capture Camera Frame",
        "Capture a single frame from the camera for AI vision analysis",
        ActionType::CaptureImage, RiskLevel::Medium, false,
        { "Camera" },
        {}
    });

    // ── Reminder Tool (LOW risk) ──────────────────────────
    registerTool({
        "create_reminder", "Create Reminder",
        "Schedule a timed reminder notification",
        ActionType::CreateReminder, RiskLevel::Low, false,
        {},
        {
            {"text", "Reminder content", true},
            {"delay_seconds", "Delay in seconds before reminder fires", false}
        }
    });

    hal::Logger::get().info("UNI-Tools",
        "Tool Registry initialized with " + std::to_string(m_tools.size()) + " tools.");
}

void ToolRegistry::registerTool(const ToolDefinition& tool) {
    m_tools[tool.toolId] = tool;
}

const ToolDefinition* ToolRegistry::getTool(const std::string& toolId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_tools.find(toolId);
    return (it != m_tools.end()) ? &it->second : nullptr;
}

const ToolDefinition* ToolRegistry::getToolForAction(ActionType action) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [id, tool] : m_tools) {
        if (tool.action == action) return &tool;
    }
    return nullptr;
}

std::vector<const ToolDefinition*> ToolRegistry::getAllTools() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<const ToolDefinition*> result;
    for (const auto& [id, tool] : m_tools) {
        result.push_back(&tool);
    }
    return result;
}

std::vector<const ToolDefinition*> ToolRegistry::getToolsByRisk(RiskLevel maxRisk) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<const ToolDefinition*> result;
    for (const auto& [id, tool] : m_tools) {
        if (static_cast<int>(tool.risk) <= static_cast<int>(maxRisk)) {
            result.push_back(&tool);
        }
    }
    return result;
}

bool ToolRegistry::isToolAllowed(const std::string& toolId,
                                  const std::string& /*appId*/) const {
    // Default: all registered tools are allowed for any app
    // Future: per-app tool permission registry
    const auto* tool = getTool(toolId);
    return tool != nullptr;
}

} // namespace ai
} // namespace xros
