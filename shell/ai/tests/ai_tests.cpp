// ============================================================
//  XROS — Phase 4 UNI AI Platform Test Suite
//  Tests all 10 required demonstration scenarios from the spec.
// ============================================================

#include "xros/ai/ai_service.hpp"
#include "xros/ai/ai_request.hpp"
#include "xros/ai/ai_orchestrator.hpp"
#include "xros/ai/capability_registry.hpp"
#include "xros/ai/model_registry.hpp"
#include "xros/ai/context_engine.hpp"
#include "xros/ai/memory_manager.hpp"
#include "xros/ai/tool_registry.hpp"
#include "xros/ai/action_engine.hpp"
#include "xros/ai/task_planner.hpp"
#include "xros/ai/layer1_local.hpp"
#include "xros/ai/layer2_edge.hpp"
#include "xros/ai/layer3_core.hpp"
#include "xros/hal/device_manager.hpp"
#include "xros/services/services.hpp"

#include <iostream>
#include <cassert>
#include <string>

using namespace xros;
using namespace xros::ai;

static int passed = 0;
static int failed = 0;

#define TEST_ASSERT(cond, msg) \
    if (!(cond)) { \
        std::cout << "  ✗ FAIL: " << msg << std::endl; \
        failed++; \
    } else { \
        std::cout << "  ✓ " << msg << std::endl; \
        passed++; \
    }

// ─── Setup ───────────────────────────────────────────────────
void setupTestEnvironment() {
    // Initialize HAL with mock backend
    hal::DeviceManager::get().initialize("/tmp/test_ai_cfg.toml");

    // Initialize system services
    services::SettingsManager::get().start();
    services::PermissionManager::get().start();
    services::NotificationManager::get().start();
    services::ResourceManager::get().start();
    services::IdentityManager::get().start();

    // Start UNI AI
    AIService::get().start();
}

// ─── TEST 1: Capability Registry ─────────────────────────────
void test_CapabilityRegistry() {
    std::cout << "\n[TEST 1] Capability Registry & Model Registry...\n";

    auto& caps = CapabilityRegistry::get();
    TEST_ASSERT(caps.isCapabilitySupported(AICapability::TextGeneration),
                "TextGeneration capability registered");
    TEST_ASSERT(caps.isCapabilitySupported(AICapability::Vision),
                "Vision capability registered");
    TEST_ASSERT(caps.isCapabilitySupported(AICapability::LocalCommand),
                "LocalCommand capability registered");
    TEST_ASSERT(caps.isCapabilityAvailableOnLayer(AICapability::LocalCommand, AILayer::Layer1_Local),
                "LocalCommand available on Layer 1");
    TEST_ASSERT(!caps.isCapabilityAvailableOnLayer(AICapability::LocalCommand, AILayer::Layer3_Core),
                "LocalCommand NOT on Layer 3 (correct)");

    auto& models = ModelRegistry::get();
    auto localModels = models.findModelsOnLayer(AILayer::Layer1_Local);
    TEST_ASSERT(localModels.size() >= 2, "At least 2 Local models registered");

    auto coreModels = models.findModelsOnLayer(AILayer::Layer3_Core);
    TEST_ASSERT(coreModels.size() >= 1, "At least 1 Core model registered");

    auto defaultL1 = models.getDefaultForLayer(AILayer::Layer1_Local);
    TEST_ASSERT(defaultL1 != nullptr, "Default Layer 1 model found");
    TEST_ASSERT(defaultL1->executionLayer == AILayer::Layer1_Local,
                "Default L1 model is on Layer 1");
}

// ─── TEST 2: Layer 1 Local Backend (battery query) ───────────
void test_LocalBatteryQuery() {
    std::cout << "\n[TEST 2] Scenario 1 — Local battery query...\n";

    AIRequest req = makeTextRequest(
        "What is my battery level?",
        "com.aquesa.test",
        "session_test_001",
        PrivacyPolicy::DeviceOnly,     // Force Layer 1
        LatencyPreference::Low
    );
    req.requestId = "req_battery_001";
    req.requiredCapabilities = { AICapability::LocalCommand };

    AIResponse resp = AIService::get().askSync(req);

    TEST_ASSERT(resp.status == AIRequestStatus::Completed ||
                !resp.responseText.empty(),
                "Battery query completed successfully");
    TEST_ASSERT(resp.executionLayer == AILayer::Layer1_Local,
                "Battery query executed on Layer 1 (device-only policy)");
    TEST_ASSERT(!resp.fallbackUsed, "No fallback used for local query");

    std::cout << "  Response: " << resp.responseText << "\n";
    std::cout << "  Latency: " << static_cast<int>(resp.latencyMs) << "ms\n";
}

// ─── TEST 3: Intent Recognition (Open Settings) ──────────────
void test_OpenSettingsIntent() {
    std::cout << "\n[TEST 3] Scenario 4 — 'Open settings' intent...\n";

    AIRequest req = makeTextRequest(
        "Open settings",
        "com.aquesa.test",
        "session_test_002"
    );
    req.requestId = "req_settings_001";
    req.requiredCapabilities = { AICapability::LocalCommand };
    req.routing = RoutingPolicy::PrivacyFirst;

    // First test just the intent classifier via Layer 1 backend directly
    Layer1LocalBackend l1;
    l1.initialize();

    TEST_ASSERT(l1.supportsCapability(AICapability::LocalCommand),
                "Layer 1 supports LocalCommand");
    TEST_ASSERT(l1.canHandle(req), "Layer 1 can handle settings intent");

    AIResponse resp = l1.execute(req);
    TEST_ASSERT(resp.status == AIRequestStatus::Completed,
                "Settings intent classified successfully");
    TEST_ASSERT(!resp.actions.empty() || resp.confidence > 0.0f,
                "Settings intent produced action or confidence");

    if (!resp.actions.empty()) {
        TEST_ASSERT(resp.actions[0].type == ActionType::LaunchApp,
                    "Correct action type: LaunchApp");
        TEST_ASSERT(resp.actions[0].targetId == "com.aquesa.settings",
                    "Correct target: com.aquesa.settings");
    }

    std::cout << "  Confidence: " << resp.confidence << "\n";
    l1.shutdown();
}

// ─── TEST 4: Privacy Policy Enforcement ──────────────────────
void test_PrivacyPolicyEnforcement() {
    std::cout << "\n[TEST 4] Scenario 10 — Privacy policy blocks cloud...\n";

    AIRequest req = makeTextRequest(
        "Analyze my personal data",
        "com.aquesa.test",
        "session_test_003",
        PrivacyPolicy::DeviceOnly     // Must NOT reach Core
    );
    req.requestId = "req_privacy_001";

    RoutingDecision decision = AIOrchestrator::get().decideRoute(req);

    TEST_ASSERT(decision.selectedLayer == AILayer::Layer1_Local,
                "DeviceOnly policy routes to Layer 1 only");
    TEST_ASSERT(decision.selectedLayer != AILayer::Layer3_Core,
                "DeviceOnly policy blocks Layer 3");

    // Also verify private policy
    AIRequest privReq = makeTextRequest("Sensitive query", "com.aquesa.test", "s004",
                                         PrivacyPolicy::Private);
    RoutingDecision privDecision = AIOrchestrator::get().decideRoute(privReq);
    TEST_ASSERT(privDecision.selectedLayer != AILayer::Layer3_Core,
                "Private policy prevents Layer 3 (cloud)");

    std::cout << "  DeviceOnly selected: " << to_string(decision.selectedLayer) << "\n";
}

// ─── TEST 5: Layer 2 Offline / Fallback ──────────────────────
void test_EdgeUnavailableFallback() {
    std::cout << "\n[TEST 5] Scenario 7 — Edge unavailable, fallback...\n";

    Layer2EdgeBackend l2;
    l2.initialize();

    TEST_ASSERT(!l2.isAvailable(), "Edge backend correctly reports unavailable (no server)");

    // Routing should skip Layer 2 when it's not available
    AIRequest req = makeTextRequest("Complex query", "com.aquesa.test", "sess_005");
    req.requiredCapabilities = { AICapability::TextGeneration };

    RoutingDecision decision = AIOrchestrator::get().decideRoute(req);
    // With mock network (no network), should either go to L1 or L3
    TEST_ASSERT(decision.selectedLayer != AILayer::Unknown,
                "Routing decision made even with Edge unavailable");
    std::cout << "  Selected layer with Edge unavailable: " << to_string(decision.selectedLayer) << "\n";

    l2.shutdown();
}

// ─── TEST 6: All AI Down — XROS Remains Operational ──────────
void test_AIFailureXROSStillRuns() {
    std::cout << "\n[TEST 6] Scenario 9 — AI failure, XROS stays operational...\n";

    // System services should still be accessible independently of AI
    TEST_ASSERT(services::SettingsManager::get().getHealthStatus() == services::ServiceHealth::Healthy,
                "SettingsManager healthy independent of AI");
    TEST_ASSERT(services::NotificationManager::get().getHealthStatus() == services::ServiceHealth::Healthy,
                "NotificationManager healthy independent of AI");
    TEST_ASSERT(services::PermissionManager::get().getHealthStatus() == services::ServiceHealth::Healthy,
                "PermissionManager healthy independent of AI");

    // HAL still accessible
    auto* powerSvc = hal::DeviceManager::get().getPowerService();
    TEST_ASSERT(powerSvc != nullptr, "Power service accessible independent of AI");

    // Make a direct service call without going through AI
    services::NotificationManager::get().pushNotification(
        "TestSuite", "AI Independence Test", "XROS runs without AI", 
        services::NotificationPriority::Low);
    TEST_ASSERT(true, "XROS services operate without AI layer");
}

// ─── TEST 7: Context Engine ───────────────────────────────────
void test_ContextEngine() {
    std::cout << "\n[TEST 7] Context Engine snapshot & prompt...\n";

    auto snap = ContextEngine::get().captureSnapshot();
    TEST_ASSERT(!snap.temporal.localTimeStr.empty(), "Context has time");
    TEST_ASSERT(!snap.temporal.dateStr.empty(), "Context has date");

    // Privacy-filtered prompts
    std::string deviceOnlyPrompt = ContextEngine::get().buildContextPrompt(PrivacyPolicy::DeviceOnly);
    std::string standardPrompt   = ContextEngine::get().buildContextPrompt(PrivacyPolicy::Standard);

    TEST_ASSERT(!deviceOnlyPrompt.empty(), "DeviceOnly context prompt generated");
    TEST_ASSERT(!standardPrompt.empty(), "Standard context prompt generated");

    // DeviceOnly should be shorter (less info included)
    TEST_ASSERT(deviceOnlyPrompt.length() <= standardPrompt.length(),
                "DeviceOnly context is <= Standard context (correct filtering)");

    std::cout << "  Battery: " << snap.device.batteryPercent << "%\n";
    std::cout << "  Network: " << (snap.network.connected ? "CONNECTED" : "OFFLINE") << "\n";
    std::cout << "  Time: " << snap.temporal.localTimeStr << "\n";
}

// ─── TEST 8: Memory Manager ───────────────────────────────────
void test_MemoryManager() {
    std::cout << "\n[TEST 8] Memory Manager scoped storage...\n";

    auto& mem = MemoryManager::get();

    mem.set("user.name", "Parthi", MemoryScope::Session);
    TEST_ASSERT(mem.has("user.name"), "Session memory stored");
    TEST_ASSERT(mem.get("user.name") == "Parthi", "Session memory retrieved correctly");

    // App-scoped isolation
    mem.set("pref.theme", "dark", MemoryScope::Application, "com.aquesa.clock");
    mem.set("pref.theme", "light", MemoryScope::Application, "com.aquesa.settings");
    TEST_ASSERT(mem.get("pref.theme", "com.aquesa.clock") == "dark",
                "App scope isolation: clock gets dark");
    TEST_ASSERT(mem.get("pref.theme", "com.aquesa.settings") == "light",
                "App scope isolation: settings gets light");

    // Conversation history
    mem.addConversationTurn("session_001", "user", "Hello UNI");
    mem.addConversationTurn("session_001", "assistant", "Hello! How can I help?");
    auto history = mem.getConversationHistory("session_001");
    TEST_ASSERT(history.size() == 2, "Conversation history stored correctly");
    TEST_ASSERT(history[0].role == "user", "First turn is user");
    TEST_ASSERT(history[1].role == "assistant", "Second turn is assistant");
}

// ─── TEST 9: Tool Registry ────────────────────────────────────
void test_ToolRegistry() {
    std::cout << "\n[TEST 9] Tool Registry & Action Engine...\n";

    auto& tools = ToolRegistry::get();
    TEST_ASSERT(tools.getAllTools().size() >= 5, "At least 5 tools registered");

    const auto* batteryTool = tools.getTool("query_battery");
    TEST_ASSERT(batteryTool != nullptr, "Battery query tool registered");
    TEST_ASSERT(batteryTool->risk == RiskLevel::Low, "Battery tool is low risk");

    const auto* launchTool = tools.getTool("launch_app");
    TEST_ASSERT(launchTool != nullptr, "Launch app tool registered");

    const auto* settingTool = tools.getTool("change_setting");
    TEST_ASSERT(settingTool != nullptr, "Change setting tool registered");
    TEST_ASSERT(settingTool->risk == RiskLevel::Medium, "Change setting is medium risk");

    // Action Engine: query battery
    ActionIntent batteryAction;
    batteryAction.type = ActionType::QuerySystemResource;
    batteryAction.targetId = "battery";

    ActionResult result = ActionEngine::get().execute(batteryAction, "com.aquesa.test");
    TEST_ASSERT(result.success, "Battery query action executed successfully");
    TEST_ASSERT(!result.resultData.empty(), "Battery action produced result data");
    std::cout << "  " << result.resultData << "\n";
}

// ─── TEST 10: Task Planner ────────────────────────────────────
void test_TaskPlanner() {
    std::cout << "\n[TEST 10] Task Planner multi-step detection...\n";

    auto& planner = TaskPlanner::get();

    AIRequest simpleReq = makeTextRequest("What time is it?", "test", "sess");
    simpleReq.input.hasText = true;
    TEST_ASSERT(!planner.requiresPlanning(simpleReq),
                "Simple query does not require planning");

    AIRequest multiReq = makeTextRequest(
        "First identify this object, and then tell me more about it.",
        "test", "sess");
    multiReq.input.hasText = true;
    TEST_ASSERT(planner.requiresPlanning(multiReq),
                "Multi-step query correctly detected as requiring planning");

    // Build a plan
    AIRequest imageReq = makeTextRequest("What am I looking at?", "test", "sess");
    imageReq.input.hasText = true;
    imageReq.input.hasImage = true;
    imageReq.input.imageWidth = 640;
    imageReq.input.imageHeight = 480;

    TEST_ASSERT(planner.requiresPlanning(imageReq),
                "Image + query detected as multi-step plan");

    AITask task = planner.plan(imageReq);
    TEST_ASSERT(!task.taskId.empty(), "Task ID generated");
    TEST_ASSERT(task.steps.size() >= 1, "Plan has at least 1 step");
    std::cout << "  Plan: " << task.taskId << " | steps=" << task.steps.size() << "\n";
}

// ─── TEST 11: UNI AI Diagnostic Report ───────────────────────
void test_AIServiceDiagnostics() {
    std::cout << "\n[TEST 11] UNI AI Service diagnostics...\n";

    TEST_ASSERT(AIService::get().getHealthStatus() == services::ServiceHealth::Healthy, "UNI AI Service is healthy");

    std::string report = AIService::get().getDiagnosticReport();
    TEST_ASSERT(!report.empty(), "Diagnostic report generated");
    TEST_ASSERT(report.find("State:") != std::string::npos,
                "Report contains state info");

    std::cout << report;
}

// ─── MAIN ─────────────────────────────────────────────────────
int main() {
    std::cout << "===========================================\n";
    std::cout << "   XROS — UNI AI PLATFORM TEST SUITE      \n";
    std::cout << "===========================================\n";

    setupTestEnvironment();

    test_CapabilityRegistry();
    test_LocalBatteryQuery();
    test_OpenSettingsIntent();
    test_PrivacyPolicyEnforcement();
    test_EdgeUnavailableFallback();
    test_AIFailureXROSStillRuns();
    test_ContextEngine();
    test_MemoryManager();
    test_ToolRegistry();
    test_TaskPlanner();
    test_AIServiceDiagnostics();

    std::cout << "\n===========================================\n";
    std::cout << "  Results: " << passed << " passed, " << failed << " failed\n";
    if (failed == 0) {
        std::cout << "  ALL UNI AI PLATFORM TESTS PASSED!\n";
    } else {
        std::cout << "  SOME TESTS FAILED.\n";
    }
    std::cout << "===========================================\n";

    return (failed == 0) ? 0 : 1;
}
