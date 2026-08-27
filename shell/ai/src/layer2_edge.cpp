#include "xros/ai/layer2_edge.hpp"
#include "xros/hal/logger.hpp"
#include <algorithm>
#include <sstream>
#include <chrono>

namespace xros {
namespace ai {

bool Layer2EdgeBackend::initialize() {
    hal::Logger::get().info("UNI-L2",
        "Layer 2 Edge backend initialized. Endpoint: " +
        m_edgeHost + ":" + std::to_string(m_edgePort));
    m_initialized = true;
    // Check live connectivity on init
    m_connected = checkConnectivity();
    return true;
}

void Layer2EdgeBackend::shutdown() {
    m_initialized = false;
    m_connected = false;
    hal::Logger::get().info("UNI-L2", "Layer 2 Edge backend shutdown.");
}

bool Layer2EdgeBackend::isAvailable() const {
    return m_initialized && m_connected;
}

bool Layer2EdgeBackend::isOnline() const {
    return m_connected;
}

bool Layer2EdgeBackend::supportsCapability(AICapability cap) const {
    static const std::vector<AICapability> supported = {
        AICapability::Vision,
        AICapability::OCR,
        AICapability::ImageUnderstanding,
        AICapability::ObjectDetection,
        AICapability::TextGeneration,
        AICapability::Summarization,
        AICapability::Multimodal,
        AICapability::SpeechToText,
        AICapability::Reasoning,
        AICapability::ContextAnalysis,
        AICapability::ToolCalling
    };
    return std::find(supported.begin(), supported.end(), cap) != supported.end();
}

bool Layer2EdgeBackend::canHandle(const AIRequest& request) const {
    if (!isAvailable()) return false;
    if (request.privacy == PrivacyPolicy::DeviceOnly) return false;
    for (const auto& cap : request.requiredCapabilities) {
        if (!supportsCapability(cap)) return false;
    }
    return true;
}

bool Layer2EdgeBackend::checkConnectivity() const {
    // Simulation: In development, edge is always "unavailable" (no edge server running).
    // When a real edge server is deployed, use a TCP health check here.
    // This ensures graceful fallback to Layer 3 during development.
    return false;
}

void Layer2EdgeBackend::setEdgeEndpoint(const std::string& host, uint16_t port) {
    m_edgeHost = host;
    m_edgePort = port;
}

AIResponse Layer2EdgeBackend::execute(const AIRequest& request) {
    auto start = std::chrono::steady_clock::now();
    AIResponse resp;
    resp.requestId = request.requestId;
    resp.executionLayer = AILayer::Layer2_Edge;
    resp.modelId = "edge.multimodal.v1";
    resp.providerId = "edge";

    if (!isAvailable()) {
        resp.status = AIRequestStatus::Failed;
        resp.errorMessage = "Edge backend unavailable (no edge server connected).";
        return resp;
    }

    // Edge execution would happen here via socket/HTTP to edge compute node
    // Simulation placeholder:
    resp.responseText = "[EDGE] Processed: " + request.input.text;
    resp.confidence = 0.82f;
    resp.status = AIRequestStatus::Completed;

    auto end = std::chrono::steady_clock::now();
    resp.latencyMs = static_cast<float>(
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());
    return resp;
}

std::string Layer2EdgeBackend::getDiagnosticInfo() const {
    std::ostringstream oss;
    oss << "Layer2EdgeBackend | endpoint=" << m_edgeHost << ":" << m_edgePort;
    oss << " | connected=" << (m_connected ? "YES" : "NO");
    oss << " | available=" << (isAvailable() ? "YES" : "NO");
    return oss.str();
}

} // namespace ai
} // namespace xros
