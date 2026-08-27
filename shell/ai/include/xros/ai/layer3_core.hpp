#pragma once

#include "xros/ai/i_layer_backend.hpp"
#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include <string>
#include <vector>
#include <functional>

// ============================================================
//  UNI AI — Layer 3: Core AI Gateway
//  Routes through OpenRouter to cloud LLMs.
//  Applications never interact with this directly.
//  API key is never stored in app code or logs.
// ============================================================

namespace xros {
namespace ai {

struct CoreFallbackChain {
    std::string primaryModelId;
    std::vector<std::string> fallbackModelIds;
};

class Layer3CoreBackend : public ILayerBackend {
public:
    AILayer getLayer() const override { return AILayer::Layer3_Core; }
    std::string getProviderId() const override { return "openrouter"; }

    bool initialize() override;
    void shutdown() override;

    bool isAvailable() const override;
    bool isOnline() const override;

    bool supportsCapability(AICapability cap) const override;
    bool canHandle(const AIRequest& request) const override;

    AIResponse execute(const AIRequest& request) override;
    bool supportsStreaming() const override { return true; }
    void executeStreaming(
        const AIRequest& request,
        std::function<void(const AIStreamChunk&)> onChunk) override;

    std::string getDiagnosticInfo() const override;

    // Configuration (called during UNI service init from secure config)
    void setApiKey(const std::string& key);       // Key is never logged
    void setGatewayUrl(const std::string& url);
    void setFallbackChain(const CoreFallbackChain& chain);

private:
    bool m_initialized = false;
    bool m_networkAvailable = false;
    std::string m_apiKey;                         // Held in memory only
    std::string m_gatewayUrl = "https://openrouter.ai/api/v1/chat/completions";
    CoreFallbackChain m_fallbackChain;

    // HTTP helpers (libcurl abstraction)
    AIResponse callOpenRouter(const AIRequest& req,
                              const std::string& modelName,
                              bool streaming,
                              std::function<void(const AIStreamChunk&)> onChunk = nullptr);

    std::string buildRequestJson(const AIRequest& req, const std::string& modelName) const;
    AIResponse parseResponseJson(const std::string& json, const AIRequest& req,
                                  float latencyMs, const std::string& modelId) const;

    bool checkNetworkAvailability() const;
};

} // namespace ai
} // namespace xros
