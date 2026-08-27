#pragma once

#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include <string>
#include <vector>
#include <map>
#include <mutex>

// ============================================================
//  UNI AI — Tool Registry
//  Declares all XROS OS tools available to AI.
//  Every tool has a risk level and required permissions.
//  AI cannot call a tool not registered here.
// ============================================================

namespace xros {
namespace ai {

struct ToolDefinition {
    std::string toolId;                         // Unique tool identifier
    std::string name;                           // Human name
    std::string description;                    // What this tool does
    ActionType action;                          // Mapped action type
    RiskLevel risk = RiskLevel::Low;
    bool requiresConfirmation = false;          // High-risk: prompt user

    // Required permission(s) to call this tool
    // References xros::services::PermissionScope string values
    std::vector<std::string> requiredPermissions;

    // Parameters this tool accepts
    struct ToolParam {
        std::string name;
        std::string description;
        bool required = false;
    };
    std::vector<ToolParam> parameters;
};

class ToolRegistry {
public:
    static ToolRegistry& get();

    void initialize();
    void registerTool(const ToolDefinition& tool);

    const ToolDefinition* getTool(const std::string& toolId) const;
    const ToolDefinition* getToolForAction(ActionType action) const;
    std::vector<const ToolDefinition*> getAllTools() const;
    std::vector<const ToolDefinition*> getToolsByRisk(RiskLevel maxRisk) const;

    // Returns whether a given application ID is allowed to use a tool
    bool isToolAllowed(const std::string& toolId, const std::string& appId) const;

private:
    ToolRegistry() = default;
    mutable std::mutex m_mutex;
    std::map<std::string, ToolDefinition> m_tools;
};

} // namespace ai
} // namespace xros
