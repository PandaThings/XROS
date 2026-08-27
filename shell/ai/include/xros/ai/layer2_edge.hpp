#pragma once

#include "xros/ai/i_layer_backend.hpp"
#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include <string>
#include <chrono>

// ============================================================
//  UNI AI — Layer 2: Edge AI Backend
//  Communicates with nearby compute (phone, server, edge node).
//  Provides medium-latency, medium-complexity inference
//  without full cloud costs/latency.
// ============================================================

namespace xros {
namespace ai {

class Layer2EdgeBackend : public ILayerBackend {
public:
    AILayer getLayer() const override { return AILayer::Layer2_Edge; }
    std::string getProviderId() const override { return "edge"; }

    bool initialize() override;
    void shutdown() override;

    bool isAvailable() const override;
    bool isOnline() const override;

    bool supportsCapability(AICapability cap) const override;
    bool canHandle(const AIRequest& request) const override;

    AIResponse execute(const AIRequest& request) override;
    std::string getDiagnosticInfo() const override;

    // Edge configuration
    void setEdgeEndpoint(const std::string& host, uint16_t port);

private:
    bool m_initialized = false;
    bool m_connected = false;
    std::string m_edgeHost = "localhost";
    uint16_t m_edgePort = 8765;

    bool checkConnectivity() const;
};

} // namespace ai
} // namespace xros
