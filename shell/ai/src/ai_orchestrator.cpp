#include "xros/ai/ai_orchestrator.hpp"
#include "xros/ai/capability_registry.hpp"
#include "xros/ai/model_registry.hpp"
#include "xros/hal/logger.hpp"
#include "xros/hal/device_manager.hpp"
#include <algorithm>
#include <sstream>

namespace xros {
namespace ai {

AIOrchestrator& AIOrchestrator::get() {
    static AIOrchestrator instance;
    return instance;
}

bool AIOrchestrator::initialize(
    std::shared_ptr<ILayerBackend> layer1,
    std::shared_ptr<ILayerBackend> layer2,
    std::shared_ptr<ILayerBackend> layer3) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_layer1 = layer1;
    m_layer2 = layer2;
    m_layer3 = layer3;
    m_initialized = true;
    hal::Logger::get().info("UNI-Orchestrator", "AI Orchestrator initialized with 3-tier backend.");
    return true;
}

void AIOrchestrator::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_initialized = false;
    hal::Logger::get().info("UNI-Orchestrator", "AI Orchestrator shutdown.");
}

ILayerBackend* AIOrchestrator::getBackend(AILayer layer) const {
    switch (layer) {
        case AILayer::Layer1_Local: return m_layer1.get();
        case AILayer::Layer2_Edge:  return m_layer2.get();
        case AILayer::Layer3_Core:  return m_layer3.get();
        default: return nullptr;
    }
}

AILayer AIOrchestrator::nextLayer(AILayer current) const {
    switch (current) {
        case AILayer::Layer1_Local: return AILayer::Layer2_Edge;
        case AILayer::Layer2_Edge:  return AILayer::Layer3_Core;
        default: return AILayer::Unknown;
    }
}

bool AIOrchestrator::isNetworkAvailable() const {
    auto* netSvc = hal::DeviceManager::get().getNetworkService();
    return netSvc && netSvc->isConnected();
}

bool AIOrchestrator::privacyAllowsLayer(PrivacyPolicy policy, AILayer layer) const {
    switch (policy) {
        case PrivacyPolicy::DeviceOnly:
            return layer == AILayer::Layer1_Local;
        case PrivacyPolicy::Private:
            return layer == AILayer::Layer1_Local || layer == AILayer::Layer2_Edge;
        case PrivacyPolicy::Sensitive:
        case PrivacyPolicy::Standard:
        case PrivacyPolicy::Public:
            return true;  // All layers permitted
    }
    return false;
}

bool AIOrchestrator::layerSatisfiesCapabilities(
    ILayerBackend* backend, const std::vector<AICapability>& caps) const {
    if (!backend || !backend->isAvailable()) return false;
    for (const auto& cap : caps) {
        if (!backend->supportsCapability(cap)) return false;
    }
    return true;
}

RoutingDecision AIOrchestrator::decideRoute(const AIRequest& request) const {
    RoutingDecision decision;
    decision.escalationEnabled = request.allowFallback;
    decision.confidenceThreshold = 0.70f;

    bool networkAvailable = isNetworkAvailable();

    // ── Apply RoutingPolicy ────────────────────────────────
    // Build priority order based on policy
    std::vector<AILayer> layerOrder;
    switch (request.routing) {
        case RoutingPolicy::PrivacyFirst:
            layerOrder = { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core };
            break;
        case RoutingPolicy::LatencyFirst:
            layerOrder = { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core };
            break;
        case RoutingPolicy::QualityFirst:
            layerOrder = { AILayer::Layer3_Core, AILayer::Layer2_Edge, AILayer::Layer1_Local };
            break;
        case RoutingPolicy::CostFirst:
            layerOrder = { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core };
            break;
        case RoutingPolicy::OfflineFirst:
            layerOrder = { AILayer::Layer1_Local };  // Network layers not tried
            break;
        case RoutingPolicy::Balanced:
        default:
            layerOrder = { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core };
            break;
    }

    // ── Layer Selection ───────────────────────────────────
    for (AILayer layer : layerOrder) {
        // Privacy gate
        if (!privacyAllowsLayer(request.privacy, layer)) {
            continue;
        }

        // Network gate for cloud layers
        if ((layer == AILayer::Layer2_Edge || layer == AILayer::Layer3_Core) &&
            !networkAvailable) {
            continue;
        }

        auto* backend = getBackend(layer);
        if (!backend) continue;

        if (layerSatisfiesCapabilities(backend, request.requiredCapabilities)) {
            decision.selectedLayer = layer;
            decision.rationale = "Layer " + to_string(layer) + " satisfies all required capabilities.";

            // Find the best model on this layer
            auto models = ModelRegistry::get().findModelsForRequest(
                request.requiredCapabilities, layer);
            if (!models.empty()) {
                decision.selectedModelId = models[0]->modelId;
            }
            break;
        }
    }

    if (decision.selectedLayer == AILayer::Unknown) {
        // Absolute fallback: local always available
        decision.selectedLayer = AILayer::Layer1_Local;
        decision.rationale = "No ideal layer found — falling back to Layer 1 Local.";
        decision.selectedModelId = "local.intent.v1";
    }

    return decision;
}

AIResponse AIOrchestrator::executeWithEscalation(
    const AIRequest& request, const RoutingDecision& decision) {

    AILayer currentLayer = decision.selectedLayer;
    bool first = true;

    while (currentLayer != AILayer::Unknown) {
        auto* backend = getBackend(currentLayer);
        if (!backend || !backend->isAvailable()) {
            currentLayer = nextLayer(currentLayer);
            continue;
        }

        hal::Logger::get().info("UNI-Orchestrator",
            "Executing on layer: " + to_string(currentLayer) +
            " model: " + decision.selectedModelId);

        AIResponse resp = backend->execute(request);

        // On success, or if escalation disabled, return
        if (resp.status == AIRequestStatus::Completed) {
            // Check confidence threshold for escalation
            if (!decision.escalationEnabled ||
                resp.confidence >= decision.confidenceThreshold ||
                currentLayer == AILayer::Layer3_Core) {
                return resp;
            }

            // Low confidence — escalate
            hal::Logger::get().info("UNI-Orchestrator",
                "Confidence " + std::to_string(resp.confidence) +
                " below threshold. Escalating from " + to_string(currentLayer));
            currentLayer = nextLayer(currentLayer);

            // Skip if privacy doesn't allow escalation target
            if (currentLayer != AILayer::Unknown &&
                !privacyAllowsLayer(request.privacy, currentLayer)) {
                return resp;  // Return what we have
            }
            if (!first) resp.fallbackUsed = true;
            continue;
        }

        // Request failed on this layer — try next
        hal::Logger::get().info("UNI-Orchestrator",
            "Layer " + to_string(currentLayer) + " failed: " + resp.errorMessage);
        currentLayer = nextLayer(currentLayer);
        first = false;
    }

    // All layers exhausted
    AIResponse failResp;
    failResp.requestId = request.requestId;
    failResp.status = AIRequestStatus::Failed;
    failResp.errorMessage = "All AI layers exhausted. No response could be generated.";
    failResp.executionLayer = AILayer::Unknown;
    return failResp;
}

AIResponse AIOrchestrator::route(const AIRequest& request) {
    if (!m_initialized) {
        AIResponse err;
        err.requestId = request.requestId;
        err.status = AIRequestStatus::Failed;
        err.errorMessage = "AI Orchestrator not initialized.";
        return err;
    }

    RoutingDecision decision = decideRoute(request);

    hal::Logger::get().info("UNI-Orchestrator",
        "Routing decision: layer=" + to_string(decision.selectedLayer) +
        " model=" + decision.selectedModelId +
        " | " + decision.rationale);

    return executeWithEscalation(request, decision);
}

void AIOrchestrator::routeStreaming(
    const AIRequest& request,
    std::function<void(const AIStreamChunk&)> onChunk) {

    RoutingDecision decision = decideRoute(request);
    auto* backend = getBackend(decision.selectedLayer);

    if (backend && backend->supportsStreaming()) {
        backend->executeStreaming(request, onChunk);
    } else if (backend) {
        // Backend doesn't support streaming — execute blocking and emit single chunk
        AIResponse resp = backend->execute(request);
        AIStreamChunk chunk;
        chunk.requestId = request.requestId;
        chunk.textDelta = resp.responseText;
        chunk.isFinal = true;
        chunk.status = resp.status;
        onChunk(chunk);
    }
}

} // namespace ai
} // namespace xros
