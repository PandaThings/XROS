#pragma once

#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include <functional>
#include <memory>
#include <string>

// ============================================================
//  UNI AI — Backend Layer Abstraction Interface
//  All three execution tiers implement this interface.
//  The Orchestrator only sees ILayerBackend.
// ============================================================

namespace xros {
namespace ai {

class ILayerBackend {
public:
    virtual ~ILayerBackend() = default;

    // Identity
    virtual AILayer getLayer() const = 0;
    virtual std::string getProviderId() const = 0;

    // Lifecycle
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Status
    virtual bool isAvailable() const = 0;
    virtual bool isOnline() const { return true; }

    // Capability
    virtual bool supportsCapability(AICapability cap) const = 0;
    virtual bool canHandle(const AIRequest& request) const = 0;

    // Execution
    virtual AIResponse execute(const AIRequest& request) = 0;

    // Streaming (optional — default: unsupported)
    virtual bool supportsStreaming() const { return false; }
    virtual void executeStreaming(
        const AIRequest& request,
        std::function<void(const AIStreamChunk&)> onChunk) {
        // Default: execute blocking and return single chunk
        AIResponse resp = execute(request);
        AIStreamChunk chunk;
        chunk.requestId = request.requestId;
        chunk.textDelta = resp.responseText;
        chunk.isFinal = true;
        chunk.status = resp.status;
        onChunk(chunk);
    }

    // Health / diagnostics
    virtual std::string getDiagnosticInfo() const { return ""; }
};

} // namespace ai
} // namespace xros
