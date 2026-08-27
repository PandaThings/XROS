#pragma once

#include "xros/ai/i_layer_backend.hpp"
#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include <string>
#include <map>

// ============================================================
//  UNI AI — Layer 1: Local AI Backend
//  Runs on-device, fully offline, lowest latency.
//  Handles: intent recognition, basic commands, local Q&A,
//           simple OCR, classification, offline fallback.
// ============================================================

namespace xros {
namespace ai {

class Layer1LocalBackend : public ILayerBackend {
public:
    AILayer getLayer() const override { return AILayer::Layer1_Local; }
    std::string getProviderId() const override { return "local"; }

    bool initialize() override;
    void shutdown() override;

    bool isAvailable() const override;
    bool isOnline() const override { return true; }  // Always available offline

    bool supportsCapability(AICapability cap) const override;
    bool canHandle(const AIRequest& request) const override;

    AIResponse execute(const AIRequest& request) override;
    std::string getDiagnosticInfo() const override;

private:
    bool m_initialized = false;

    // Local intent classification
    AIResponse handleLocalCommand(const AIRequest& req) const;
    AIResponse handleLocalQuery(const AIRequest& req) const;
    AIResponse handleOCR(const AIRequest& req) const;
    AIResponse handleClassification(const AIRequest& req) const;

    // Simple rule-based intent engine for local commands
    struct LocalIntent {
        ActionType action;
        std::string targetId;
        std::string parameter;
        float confidence;
    };
    LocalIntent classifyIntent(const std::string& text) const;
};

} // namespace ai
} // namespace xros
