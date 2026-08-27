#pragma once

#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include "xros/ai/tool_registry.hpp"
#include <string>
#include <vector>
#include <mutex>

// ============================================================
//  UNI AI — Action Engine
//  Translates AI-produced ActionIntents into authorized
//  XROS Service API calls.
//
//  ARCHITECTURE:
//    AI produces Intent
//       → Action Engine validates permission
//       → Calls XROS Service (NOT hardware directly)
//       → Returns result
// ============================================================

namespace xros {
namespace ai {

struct ActionResult {
    std::string actionId;
    ActionType type;
    bool success = false;
    std::string resultData;
    std::string errorMessage;
    float executionMs = 0.0f;
    bool permissionDenied = false;
    bool confirmationRequired = false;
};

class ActionEngine {
public:
    static ActionEngine& get();

    void initialize();

    // Execute a single action intent
    ActionResult execute(const ActionIntent& intent, const std::string& appId);

    // Execute a batch of action intents from an AI response
    std::vector<ActionResult> executeBatch(
        const std::vector<ActionIntent>& intents, const std::string& appId);

    bool isInitialized() const { return m_initialized; }

private:
    ActionEngine() = default;
    bool m_initialized = false;
    mutable std::mutex m_mutex;

    // Individual action handlers — each calls into XROS services
    ActionResult handleLaunchApp(const ActionIntent& intent, const std::string& appId);
    ActionResult handleTerminateApp(const ActionIntent& intent, const std::string& appId);
    ActionResult handleChangeSetting(const ActionIntent& intent, const std::string& appId);
    ActionResult handlePushNotification(const ActionIntent& intent, const std::string& appId);
    ActionResult handleQuerySystemResource(const ActionIntent& intent, const std::string& appId);
    ActionResult handleQueryHardwareStatus(const ActionIntent& intent, const std::string& appId);
    ActionResult handleAdjustSpatialWindow(const ActionIntent& intent, const std::string& appId);

    // Permission validation before any execution
    bool checkPermission(const std::string& toolId, const std::string& appId) const;
};

} // namespace ai
} // namespace xros
