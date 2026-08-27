#pragma once

#include "xros/ai/ai_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <cstdint>

// ============================================================
//  UNI AI — Request & Response Contracts
// ============================================================

namespace xros {
namespace ai {

// ----------------------------------------------------------
// AIInput — unified multimodal input container
// ----------------------------------------------------------
struct AIInput {
    std::string text;                  // Natural language prompt
    std::vector<uint8_t> imageData;    // Raw RGBA image frame (optional)
    uint32_t imageWidth = 0;
    uint32_t imageHeight = 0;
    std::vector<uint8_t> audioData;    // Raw PCM audio (optional)
    uint32_t audioSampleRate = 0;
    bool hasImage = false;
    bool hasAudio = false;
    bool hasText = false;
};

// ----------------------------------------------------------
// AIRequest — canonical request from any XROS SDK app or shell
// ----------------------------------------------------------
struct AIRequest {
    // Identity
    std::string requestId;
    std::string sessionId;
    std::string applicationId;          // e.g. "com.aquesa.clock"

    // Input
    AIInput input;

    // Capability requirements
    std::vector<AICapability> requiredCapabilities;   // Must have ALL
    std::vector<AICapability> preferredCapabilities;  // Nice to have

    // Quality & performance
    LatencyPreference latency = LatencyPreference::Normal;
    QualityClass quality = QualityClass::Balanced;

    // Privacy & routing
    PrivacyPolicy privacy = PrivacyPolicy::Standard;
    RoutingPolicy routing = RoutingPolicy::Balanced;

    // Network
    bool networkRequired = false;       // If true, fail immediately when offline
    bool allowFallback = true;          // Allow degraded layer fallback

    // Execution controls
    bool streaming = false;             // Stream tokens back
    bool toolsAllowed = true;           // Allow action engine execution
    uint32_t timeoutMs = 10000;         // Default 10s

    // Priority
    LatencyPreference priority = LatencyPreference::Normal;

    // Optional metadata
    std::map<std::string, std::string> metadata;
};

// ----------------------------------------------------------
// ActionIntent — structured action produced by AI
// ----------------------------------------------------------
struct ActionIntent {
    ActionType type = ActionType::Unknown;
    std::string targetId;               // e.g., "com.aquesa.clock", "display.brightness"
    std::string parameter;              // Value to apply
    RiskLevel risk = RiskLevel::Low;
    bool requiresConfirmation = false;
    bool authorized = false;            // Set by ActionEngine after permission check
    std::string rawAction;              // Original model-generated action string
};

// ----------------------------------------------------------
// AIResponse — canonical response returned to caller
// ----------------------------------------------------------
struct AIResponse {
    // Request correlation
    std::string requestId;

    // Status
    AIRequestStatus status = AIRequestStatus::Pending;

    // Result
    std::string responseText;           // Natural language answer
    float confidence = 0.0f;           // 0.0–1.0 confidence score

    // Execution metadata
    AILayer executionLayer = AILayer::Unknown;
    std::string modelId;                // Which model produced the response
    std::string providerId;             // e.g., "openrouter", "local", "edge"
    float latencyMs = 0.0f;
    bool fallbackUsed = false;          // True if a fallback layer was used
    AILayer primaryLayerAttempted = AILayer::Unknown;

    // Actions to execute (if AI produced tool calls)
    std::vector<ActionIntent> actions;

    // Error info
    std::string errorMessage;

    // Diagnostics (populated when requested)
    std::map<std::string, std::string> diagnostics;
};

// ----------------------------------------------------------
// AIStreamChunk — one token/frame of a streaming response
// ----------------------------------------------------------
struct AIStreamChunk {
    std::string requestId;
    std::string textDelta;             // Incremental text token
    bool isFinal = false;              // True on last chunk
    AIRequestStatus status = AIRequestStatus::Streaming;
    float latencyMs = 0.0f;
};

// ----------------------------------------------------------
// Helper: create a simple text request
// ----------------------------------------------------------
inline AIRequest makeTextRequest(const std::string& prompt,
                                  const std::string& appId,
                                  const std::string& sessionId,
                                  PrivacyPolicy privacy = PrivacyPolicy::Standard,
                                  LatencyPreference latency = LatencyPreference::Normal) {
    AIRequest req;
    req.applicationId = appId;
    req.sessionId = sessionId;
    req.input.text = prompt;
    req.input.hasText = true;
    req.privacy = privacy;
    req.latency = latency;
    req.requiredCapabilities = { AICapability::TextGeneration };
    return req;
}

} // namespace ai
} // namespace xros
