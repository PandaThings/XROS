#pragma once

#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include "xros/ai/i_layer_backend.hpp"
#include <memory>
#include <mutex>
#include <string>

// ============================================================
//  UNI AI — AI Orchestrator
//  Central routing & decision engine.
//  Given an AIRequest, selects the optimal execution backend
//  based on: capability, privacy, latency, network state,
//  thermal state, routing policy, and model availability.
// ============================================================

namespace xros {
namespace ai {

struct RoutingDecision {
    AILayer selectedLayer = AILayer::Unknown;
    std::string selectedModelId;
    std::string rationale;              // Diagnostic: why this layer was chosen
    bool escalationEnabled = false;     // Progressive escalation allowed
    float confidenceThreshold = 0.7f;  // Min confidence before escalating
};

class AIOrchestrator {
public:
    static AIOrchestrator& get();

    bool initialize(
        std::shared_ptr<ILayerBackend> layer1,
        std::shared_ptr<ILayerBackend> layer2,
        std::shared_ptr<ILayerBackend> layer3
    );
    void shutdown();

    // Primary entry point — select the best backend and execute
    AIResponse route(const AIRequest& request);

    // Streaming entry point
    void routeStreaming(
        const AIRequest& request,
        std::function<void(const AIStreamChunk&)> onChunk);

    // Routing decision (exposed for diagnostics & testing)
    RoutingDecision decideRoute(const AIRequest& request) const;

    bool isInitialized() const { return m_initialized; }
    bool isNetworkAvailable() const;

private:
    AIOrchestrator() = default;

    bool m_initialized = false;
    mutable std::mutex m_mutex;

    std::shared_ptr<ILayerBackend> m_layer1;
    std::shared_ptr<ILayerBackend> m_layer2;
    std::shared_ptr<ILayerBackend> m_layer3;

    // Routing helpers
    bool privacyAllowsLayer(PrivacyPolicy policy, AILayer layer) const;
    bool layerSatisfiesCapabilities(
        ILayerBackend* backend,
        const std::vector<AICapability>& caps) const;

    // Progressive escalation
    AIResponse executeWithEscalation(
        const AIRequest& request,
        const RoutingDecision& decision);

    ILayerBackend* getBackend(AILayer layer) const;
    AILayer nextLayer(AILayer current) const;
};

} // namespace ai
} // namespace xros
