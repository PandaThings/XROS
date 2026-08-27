#pragma once

#include <string>
#include <vector>
#include <cstdint>

// ============================================================
//  XROS — UNI AI Platform
//  Types, Enums & Core Contracts
// ============================================================

namespace xros {
namespace ai {

// ----------------------------------------------------------
// AI Layer / Execution Tier
// ----------------------------------------------------------
enum class AILayer {
    Layer1_Local,   // On-device, offline, lowest latency, highest privacy
    Layer2_Edge,    // Edge compute / nearby server
    Layer3_Core,    // Cloud / OpenRouter — max capability
    Unknown
};

// ----------------------------------------------------------
// UNI AI State Machine
// ----------------------------------------------------------
enum class AIState {
    Idle,
    Listening,
    Processing,
    Streaming,
    Executing,
    WaitingForUser,
    Completed,
    Failed,
    Offline
};

// ----------------------------------------------------------
// Routing Policy
// ----------------------------------------------------------
enum class RoutingPolicy {
    Balanced,       // Default: prefer local, escalate as needed
    PrivacyFirst,   // Local > Edge > Core
    LatencyFirst,   // Fastest available
    QualityFirst,   // Core > Edge > Local
    CostFirst,      // Cheapest available
    OfflineFirst    // Local only, no network
};

// ----------------------------------------------------------
// AI Capability Types
// ----------------------------------------------------------
enum class AICapability {
    TextGeneration,
    Reasoning,
    Vision,
    OCR,
    ObjectDetection,
    ImageUnderstanding,
    SpeechToText,
    TextToSpeech,
    Embedding,
    Translation,
    Summarization,
    Classification,
    ToolCalling,
    Multimodal,
    LocalCommand,
    ContextAnalysis
};

// ----------------------------------------------------------
// Privacy Classification
// ----------------------------------------------------------
enum class PrivacyPolicy {
    DeviceOnly,     // Layer 1 only — data never leaves device
    Private,        // Device preferred, no identifying info to cloud
    Sensitive,      // Requires user opt-in before cloud
    Standard,       // Can use any layer
    Public          // No restrictions
};

// ----------------------------------------------------------
// Latency Preference
// ----------------------------------------------------------
enum class LatencyPreference {
    UltraLow,       // < 50ms  — critical XR interaction
    Low,            // < 200ms — interactive
    Normal,         // < 1000ms
    Background      // No strict requirement
};

// ----------------------------------------------------------
// Quality Preference
// ----------------------------------------------------------
enum class QualityClass {
    Fast,           // Smallest/fastest model
    Balanced,       // Trade-off
    High,           // Best available
    Maximum         // Highest quality, no resource constraints
};

// ----------------------------------------------------------
// Tool Risk Level
// ----------------------------------------------------------
enum class RiskLevel {
    Low,            // Read-only or benign
    Medium,         // System action — logged
    High,           // Sensitive action — may require confirmation
    Critical        // Destructive or irreversible action
};

// ----------------------------------------------------------
// Action Types (what the Action Engine can execute)
// ----------------------------------------------------------
enum class ActionType {
    LaunchApp,
    TerminateApp,
    PauseApp,
    ResumeApp,
    ChangeSetting,
    PushNotification,
    QuerySystemResource,
    QueryHardwareStatus,
    AdjustSpatialWindow,
    CaptureImage,
    SetVolume,
    SetBrightness,
    CreateReminder,
    SearchInformation,
    Unknown
};

// ----------------------------------------------------------
// AI Request Status
// ----------------------------------------------------------
enum class AIRequestStatus {
    Pending,
    Routing,
    Executing,
    Streaming,
    Completed,
    Failed,
    Cancelled,
    TimedOut
};

// ----------------------------------------------------------
// Model Privacy Class
// ----------------------------------------------------------
enum class ModelPrivacyClass {
    DeviceLocal,    // Runs entirely on-device
    EdgeLocal,      // Edge — stays within trusted network
    Cloud,          // External cloud provider
    Unknown
};

// ----------------------------------------------------------
// Utility: string conversions for logging
// ----------------------------------------------------------
inline std::string to_string(AILayer l) {
    switch (l) {
        case AILayer::Layer1_Local: return "LOCAL";
        case AILayer::Layer2_Edge:  return "EDGE";
        case AILayer::Layer3_Core:  return "CORE";
        default:                    return "UNKNOWN";
    }
}

inline std::string to_string(AIState s) {
    switch (s) {
        case AIState::Idle:           return "IDLE";
        case AIState::Listening:      return "LISTENING";
        case AIState::Processing:     return "PROCESSING";
        case AIState::Streaming:      return "STREAMING";
        case AIState::Executing:      return "EXECUTING";
        case AIState::WaitingForUser: return "WAITING_FOR_USER";
        case AIState::Completed:      return "COMPLETED";
        case AIState::Failed:         return "FAILED";
        case AIState::Offline:        return "OFFLINE";
        default:                      return "UNKNOWN";
    }
}

inline std::string to_string(AICapability c) {
    switch (c) {
        case AICapability::TextGeneration:    return "TEXT_GENERATION";
        case AICapability::Reasoning:         return "REASONING";
        case AICapability::Vision:            return "VISION";
        case AICapability::OCR:               return "OCR";
        case AICapability::ObjectDetection:   return "OBJECT_DETECTION";
        case AICapability::ImageUnderstanding:return "IMAGE_UNDERSTANDING";
        case AICapability::SpeechToText:      return "SPEECH_TO_TEXT";
        case AICapability::TextToSpeech:      return "TEXT_TO_SPEECH";
        case AICapability::Embedding:         return "EMBEDDING";
        case AICapability::Translation:       return "TRANSLATION";
        case AICapability::Summarization:     return "SUMMARIZATION";
        case AICapability::Classification:    return "CLASSIFICATION";
        case AICapability::ToolCalling:       return "TOOL_CALLING";
        case AICapability::Multimodal:        return "MULTIMODAL";
        case AICapability::LocalCommand:      return "LOCAL_COMMAND";
        case AICapability::ContextAnalysis:   return "CONTEXT_ANALYSIS";
        default:                              return "UNKNOWN";
    }
}

inline std::string to_string(PrivacyPolicy p) {
    switch (p) {
        case PrivacyPolicy::DeviceOnly: return "DEVICE_ONLY";
        case PrivacyPolicy::Private:    return "PRIVATE";
        case PrivacyPolicy::Sensitive:  return "SENSITIVE";
        case PrivacyPolicy::Standard:   return "STANDARD";
        case PrivacyPolicy::Public:     return "PUBLIC";
        default:                        return "UNKNOWN";
    }
}

} // namespace ai
} // namespace xros
