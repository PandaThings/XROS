#include "xros/ai/ai_service.hpp"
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
#include "xros/services/event_bus.hpp"
#include "xros/hal/logger.hpp"
#include <sstream>
#include <thread>
#include <chrono>

namespace xros {
namespace ai {

AIService& AIService::get() {
    static AIService instance;
    return instance;
}

bool AIService::start() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_started) return true;

    hal::Logger::get().info("UNI-AI", "Starting UNI AI Platform...");
    setState(AIState::Idle);

    // 1. Initialize Registries
    CapabilityRegistry::get().initialize();
    ModelRegistry::get().initialize();

    // 2. Initialize Memory
    MemoryManager::get().initialize();

    // 3. Initialize Tool Registry & Action Engine
    ToolRegistry::get().initialize();
    ActionEngine::get().initialize();

    // 4. Initialize Execution Backends
    auto l1 = std::make_shared<Layer1LocalBackend>();
    auto l2 = std::make_shared<Layer2EdgeBackend>();
    auto l3 = std::make_shared<Layer3CoreBackend>();

    l1->initialize();
    l2->initialize();
    l3->initialize();

    // Configure Layer 3 API key (from secure config — never hardcoded)
    if (!m_apiKey.empty()) {
        l3->setApiKey(m_apiKey);
    }

    // 5. Initialize AI Orchestrator with all 3 backends
    AIOrchestrator::get().initialize(l1, l2, l3);

    m_started = true;
    hal::Logger::get().info("UNI-AI",
        "UNI AI Platform online. L1=LOCAL L2=EDGE L3=CORE/OPENROUTER");

    publishAIStateEvent(AIState::Idle);
    return true;
}

void AIService::stop() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_started) return;

    AIOrchestrator::get().shutdown();
    MemoryManager::get().shutdown();
    m_started = false;
    setState(AIState::Idle);
    hal::Logger::get().info("UNI-AI", "UNI AI Platform shutdown.");
}

void AIService::setApiKey(const std::string& key) {
    m_apiKey = key;
    // Never logged — key stays in memory only
}

void AIService::setRoutingPolicy(RoutingPolicy policy) {
    m_routingPolicy = policy;
}

void AIService::setState(AIState s) {
    m_state = s;
}

AIState AIService::getState() const {
    return m_state;
}

void AIService::publishAIStateEvent(AIState s) {
    services::EventBus::get().publish(
        services::EventType::ServiceStateChanged,
        "UNI-AI",
        std::string("state=") + to_string(s)
    );
}

// ── Public UNI API ─────────────────────────────────────────

AIResponse AIService::askSync(const AIRequest& request) {
    setState(AIState::Processing);
    publishAIStateEvent(AIState::Processing);

    // Check if multi-step planning is needed
    AIResponse resp;
    if (TaskPlanner::get().requiresPlanning(request)) {
        auto task = TaskPlanner::get().plan(request);
        resp = TaskPlanner::get().executePlan(task);
    } else {
        resp = AIOrchestrator::get().route(request);
    }

    // Execute any actions produced by AI
    if (!resp.actions.empty()) {
        setState(AIState::Executing);
        publishAIStateEvent(AIState::Executing);

        auto results = ActionEngine::get().executeBatch(resp.actions, request.applicationId);
        // Append action results to response
        std::ostringstream oss;
        oss << resp.responseText;
        for (const auto& r : results) {
            if (r.success) oss << "\n[Action: " << r.resultData << "]";
        }
        resp.responseText = oss.str();
    }

    // Update memory
    if (request.input.hasText && !request.input.text.empty()) {
        MemoryManager::get().addConversationTurn(
            request.sessionId, "user", request.input.text);
    }
    if (!resp.responseText.empty()) {
        MemoryManager::get().addConversationTurn(
            request.sessionId, "assistant", resp.responseText);
    }

    setState(AIState::Completed);
    publishAIStateEvent(AIState::Completed);

    // Return to idle
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    setState(AIState::Idle);
    publishAIStateEvent(AIState::Idle);

    return resp;
}

void AIService::ask(const AIRequest& request,
                    std::function<void(const AIResponse&)> onComplete) {
    AIResponse resp = askSync(request);
    if (onComplete) onComplete(resp);
}

void AIService::stream(const AIRequest& request,
                       std::function<void(const AIStreamChunk&)> onChunk,
                       std::function<void(const AIResponse&)> onComplete) {
    setState(AIState::Streaming);
    publishAIStateEvent(AIState::Streaming);

    AIResponse finalResp;
    finalResp.requestId = request.requestId;

    AIOrchestrator::get().routeStreaming(request, [&](const AIStreamChunk& chunk) {
        finalResp.responseText += chunk.textDelta;
        if (onChunk) onChunk(chunk);
    });

    finalResp.status = AIRequestStatus::Completed;
    setState(AIState::Idle);
    publishAIStateEvent(AIState::Idle);

    if (onComplete) onComplete(finalResp);
}

void AIService::vision(const AIRequest& request,
                       std::function<void(const AIResponse&)> onComplete) {
    AIRequest visionReq = request;
    visionReq.requiredCapabilities = { AICapability::Vision, AICapability::ImageUnderstanding };
    ask(visionReq, onComplete);
}

std::string AIService::getDiagnosticReport() const {
    std::ostringstream oss;
    oss << "=== UNI AI Diagnostic Report ===\n";
    oss << "State: " << to_string(m_state) << "\n";
    oss << "Started: " << (m_started ? "YES" : "NO") << "\n";
    oss << "API Key: " << (m_apiKey.empty() ? "NOT SET" : "SET") << "\n";
    oss << "Orchestrator: " << (AIOrchestrator::get().isInitialized() ? "ONLINE" : "OFFLINE") << "\n";
    oss << "Models registered: ";
    oss << ModelRegistry::get().getAllModelIds().size() << "\n";
    oss << "Tools registered: ";
    oss << ToolRegistry::get().getAllTools().size() << "\n";
    return oss.str();
}

} // namespace ai
} // namespace xros
