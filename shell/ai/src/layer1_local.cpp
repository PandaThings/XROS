#include "xros/ai/layer1_local.hpp"
#include "xros/ai/capability_registry.hpp"
#include "xros/hal/logger.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <sstream>

namespace xros {
namespace ai {

bool Layer1LocalBackend::initialize() {
    hal::Logger::get().info("UNI-L1", "Layer 1 Local AI backend initialized (intent engine ready).");
    m_initialized = true;
    return true;
}

void Layer1LocalBackend::shutdown() {
    m_initialized = false;
    hal::Logger::get().info("UNI-L1", "Layer 1 Local AI backend shutdown.");
}

bool Layer1LocalBackend::isAvailable() const {
    return m_initialized;   // Always available — no network required
}

bool Layer1LocalBackend::supportsCapability(AICapability cap) const {
    static const std::vector<AICapability> supported = {
        AICapability::LocalCommand,
        AICapability::TextGeneration,
        AICapability::Classification,
        AICapability::Summarization,
        AICapability::ContextAnalysis,
        AICapability::Reasoning,
        AICapability::SpeechToText,
        AICapability::TextToSpeech,
        AICapability::OCR,
        AICapability::Vision,
        AICapability::ObjectDetection
    };
    return std::find(supported.begin(), supported.end(), cap) != supported.end();
}

bool Layer1LocalBackend::canHandle(const AIRequest& request) const {
    if (!m_initialized) return false;
    // Privacy DeviceOnly MUST use local
    if (request.privacy == PrivacyPolicy::DeviceOnly) return true;
    // Check if all required caps are locally supported
    for (const auto& cap : request.requiredCapabilities) {
        if (!supportsCapability(cap)) return false;
    }
    return true;
}

AIResponse Layer1LocalBackend::execute(const AIRequest& request) {
    auto start = std::chrono::steady_clock::now();

    AIResponse resp;
    resp.requestId = request.requestId;
    resp.executionLayer = AILayer::Layer1_Local;
    resp.modelId = "local.intent.v1";
    resp.providerId = "local";
    resp.fallbackUsed = false;

    // Route to appropriate local handler
    bool hasVision = std::find(request.requiredCapabilities.begin(),
                               request.requiredCapabilities.end(),
                               AICapability::Vision) != request.requiredCapabilities.end();
    bool hasOCR = std::find(request.requiredCapabilities.begin(),
                            request.requiredCapabilities.end(),
                            AICapability::OCR) != request.requiredCapabilities.end();
    bool hasLocal = std::find(request.requiredCapabilities.begin(),
                              request.requiredCapabilities.end(),
                              AICapability::LocalCommand) != request.requiredCapabilities.end();

    if (hasVision && request.input.hasImage) {
        resp = handleOCR(request);
    } else if (hasOCR) {
        resp = handleOCR(request);
    } else if (hasLocal || request.input.hasText) {
        resp = handleLocalCommand(request);
    } else {
        resp = handleLocalQuery(request);
    }

    auto end = std::chrono::steady_clock::now();
    resp.latencyMs = static_cast<float>(
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());

    hal::Logger::get().info("UNI-L1",
        "Request executed. Latency: " + std::to_string(static_cast<int>(resp.latencyMs)) + "ms");

    return resp;
}

Layer1LocalBackend::LocalIntent Layer1LocalBackend::classifyIntent(
    const std::string& text) const {
    LocalIntent intent;
    intent.action = ActionType::Unknown;
    intent.confidence = 0.0f;

    std::string lower = text;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    // --- App launch patterns ---
    if (lower.find("open settings") != std::string::npos ||
        lower.find("go to settings") != std::string::npos) {
        intent.action = ActionType::LaunchApp;
        intent.targetId = "com.aquesa.settings";
        intent.confidence = 0.95f;
    } else if (lower.find("open clock") != std::string::npos ||
               lower.find("show clock") != std::string::npos) {
        intent.action = ActionType::LaunchApp;
        intent.targetId = "com.aquesa.clock";
        intent.confidence = 0.95f;
    } else if (lower.find("system monitor") != std::string::npos ||
               lower.find("show stats") != std::string::npos) {
        intent.action = ActionType::LaunchApp;
        intent.targetId = "com.aquesa.systemmonitor";
        intent.confidence = 0.90f;

    // --- System queries ---
    } else if (lower.find("battery") != std::string::npos) {
        intent.action = ActionType::QuerySystemResource;
        intent.targetId = "battery";
        intent.confidence = 0.92f;
    } else if (lower.find("temperature") != std::string::npos ||
               lower.find("how hot") != std::string::npos) {
        intent.action = ActionType::QueryHardwareStatus;
        intent.targetId = "cpu_temperature";
        intent.confidence = 0.88f;
    } else if (lower.find("time") != std::string::npos ||
               lower.find("what time") != std::string::npos) {
        intent.action = ActionType::QuerySystemResource;
        intent.targetId = "time";
        intent.confidence = 0.90f;

    // --- Setting changes ---
    } else if (lower.find("brightness") != std::string::npos) {
        intent.action = ActionType::SetBrightness;
        intent.targetId = "display.brightness";
        if (lower.find("up") != std::string::npos || lower.find("increase") != std::string::npos)
            intent.parameter = "increase";
        else if (lower.find("down") != std::string::npos || lower.find("decrease") != std::string::npos)
            intent.parameter = "decrease";
        intent.confidence = 0.87f;

    } else {
        // Unknown local intent — needs escalation
        intent.action = ActionType::Unknown;
        intent.confidence = 0.20f;
    }

    return intent;
}

AIResponse Layer1LocalBackend::handleLocalCommand(const AIRequest& req) const {
    AIResponse resp;
    resp.requestId = req.requestId;
    resp.executionLayer = AILayer::Layer1_Local;
    resp.modelId = "local.intent.v1";
    resp.providerId = "local";

    if (!req.input.hasText) {
        resp.status = AIRequestStatus::Failed;
        resp.errorMessage = "No text input provided to local command handler.";
        return resp;
    }

    LocalIntent intent = classifyIntent(req.input.text);
    resp.confidence = intent.confidence;

    if (intent.action != ActionType::Unknown && intent.confidence >= 0.7f) {
        ActionIntent action;
        action.type = intent.action;
        action.targetId = intent.targetId;
        action.parameter = intent.parameter;
        action.risk = (intent.action == ActionType::LaunchApp) ? RiskLevel::Low : RiskLevel::Low;
        action.authorized = false;  // Will be set by ActionEngine

        resp.responseText = "Executing: " + intent.targetId;
        resp.actions.push_back(action);
        resp.status = AIRequestStatus::Completed;
    } else if (intent.action == ActionType::QuerySystemResource &&
               intent.targetId == "time") {
        // Inline local time query
        std::time_t t = std::time(nullptr);
        char buf[32];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
        resp.responseText = std::string("Current time: ") + buf;
        resp.confidence = 0.99f;
        resp.status = AIRequestStatus::Completed;
    } else {
        // Low confidence — can escalate
        resp.responseText = "";
        resp.confidence = intent.confidence;
        resp.status = AIRequestStatus::Completed;  // Let orchestrator decide escalation
    }

    return resp;
}

AIResponse Layer1LocalBackend::handleLocalQuery(const AIRequest& req) const {
    AIResponse resp;
    resp.requestId = req.requestId;
    resp.executionLayer = AILayer::Layer1_Local;
    resp.modelId = "local.intent.v1";
    resp.providerId = "local";

    // Basic canned responses for common questions
    std::string lower = req.input.text;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    if (lower.find("hello") != std::string::npos || lower.find("hi") != std::string::npos) {
        resp.responseText = "Hello! I'm UNI, the Aquesa XROS AI assistant. How can I help you?";
        resp.confidence = 0.95f;
    } else if (lower.find("what can you do") != std::string::npos ||
               lower.find("help") != std::string::npos) {
        resp.responseText = "I can help you open apps, check system status, "
                            "understand what you're looking at, and answer questions.";
        resp.confidence = 0.90f;
    } else {
        // Low confidence — will trigger escalation to higher layers
        resp.responseText = "";
        resp.confidence = 0.25f;
    }

    resp.status = AIRequestStatus::Completed;
    return resp;
}

AIResponse Layer1LocalBackend::handleOCR(const AIRequest& req) const {
    AIResponse resp;
    resp.requestId = req.requestId;
    resp.executionLayer = AILayer::Layer1_Local;
    resp.modelId = "local.vision.small";
    resp.providerId = "local";

    if (!req.input.hasImage) {
        resp.status = AIRequestStatus::Failed;
        resp.errorMessage = "No image input for OCR.";
        return resp;
    }

    // Simulated OCR result (replaced by real model inference when hardware arrives)
    resp.responseText = "[SIMULATION] OCR detected: Sample text from camera frame.";
    resp.confidence = 0.65f;  // Moderate confidence — may trigger escalation
    resp.status = AIRequestStatus::Completed;
    return resp;
}

AIResponse Layer1LocalBackend::handleClassification(const AIRequest& req) const {
    AIResponse resp;
    resp.requestId = req.requestId;
    resp.executionLayer = AILayer::Layer1_Local;
    resp.modelId = "local.vision.small";
    resp.providerId = "local";
    resp.responseText = "[SIMULATION] Classified scene: Indoor environment, desk, electronics.";
    resp.confidence = 0.71f;
    resp.status = AIRequestStatus::Completed;
    return resp;
}

std::string Layer1LocalBackend::getDiagnosticInfo() const {
    std::ostringstream oss;
    oss << "Layer1LocalBackend | status=";
    oss << (m_initialized ? "INITIALIZED" : "UNINITIALIZED");
    oss << " | capabilities=11 | network=NOT_REQUIRED";
    return oss.str();
}

} // namespace ai
} // namespace xros
