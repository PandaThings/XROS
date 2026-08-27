#include "xros/ai/model_registry.hpp"
#include <algorithm>

namespace xros {
namespace ai {

ModelRegistry& ModelRegistry::get() {
    static ModelRegistry instance;
    return instance;
}

void ModelRegistry::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_models.clear();

    // ── Layer 1 Local Models ──────────────────────────────
    ModelProfile localIntent;
    localIntent.modelId = "local.intent.v1";
    localIntent.displayName = "XROS Local Intent Engine";
    localIntent.version = "1.0.0";
    localIntent.providerId = "local";
    localIntent.executionLayer = AILayer::Layer1_Local;
    localIntent.capabilities = {
        AICapability::LocalCommand,
        AICapability::Classification,
        AICapability::TextGeneration,
        AICapability::Summarization,
        AICapability::ContextAnalysis
    };
    localIntent.memoryRequirementBytes = 64 * 1024 * 1024;   // 64MB
    localIntent.expectedLatencyMs = 30;
    localIntent.qualityClass = QualityClass::Fast;
    localIntent.privacyClass = ModelPrivacyClass::DeviceLocal;
    localIntent.supportsText = true;
    localIntent.isDefault = true;
    localIntent.status = ModelStatus::Available;
    m_models[localIntent.modelId] = localIntent;

    ModelProfile localVision;
    localVision.modelId = "local.vision.small";
    localVision.displayName = "XROS Local Vision Classifier";
    localVision.version = "1.0.0";
    localVision.providerId = "local";
    localVision.executionLayer = AILayer::Layer1_Local;
    localVision.capabilities = {
        AICapability::Vision,
        AICapability::OCR,
        AICapability::ObjectDetection,
        AICapability::Classification
    };
    localVision.memoryRequirementBytes = 128 * 1024 * 1024;  // 128MB
    localVision.expectedLatencyMs = 80;
    localVision.qualityClass = QualityClass::Fast;
    localVision.privacyClass = ModelPrivacyClass::DeviceLocal;
    localVision.supportsText = true;
    localVision.supportsImage = true;
    localVision.status = ModelStatus::Available;
    m_models[localVision.modelId] = localVision;

    ModelProfile localSpeech;
    localSpeech.modelId = "local.speech.whisper-tiny";
    localSpeech.displayName = "Whisper Tiny (Local)";
    localSpeech.version = "1.0.0";
    localSpeech.providerId = "local";
    localSpeech.executionLayer = AILayer::Layer1_Local;
    localSpeech.capabilities = { AICapability::SpeechToText, AICapability::TextToSpeech };
    localSpeech.memoryRequirementBytes = 40 * 1024 * 1024;   // 40MB
    localSpeech.expectedLatencyMs = 200;
    localSpeech.qualityClass = QualityClass::Fast;
    localSpeech.privacyClass = ModelPrivacyClass::DeviceLocal;
    localSpeech.supportsAudio = true;
    localSpeech.status = ModelStatus::Available;
    m_models[localSpeech.modelId] = localSpeech;

    // ── Layer 2 Edge Models ───────────────────────────────
    ModelProfile edgeMultimodal;
    edgeMultimodal.modelId = "edge.multimodal.v1";
    edgeMultimodal.displayName = "XROS Edge Multimodal";
    edgeMultimodal.version = "1.0.0";
    edgeMultimodal.providerId = "edge";
    edgeMultimodal.executionLayer = AILayer::Layer2_Edge;
    edgeMultimodal.capabilities = {
        AICapability::Vision,
        AICapability::OCR,
        AICapability::ImageUnderstanding,
        AICapability::ObjectDetection,
        AICapability::TextGeneration,
        AICapability::Summarization,
        AICapability::Multimodal,
        AICapability::SpeechToText,
        AICapability::ContextAnalysis
    };
    edgeMultimodal.expectedLatencyMs = 300;
    edgeMultimodal.qualityClass = QualityClass::Balanced;
    edgeMultimodal.privacyClass = ModelPrivacyClass::EdgeLocal;
    edgeMultimodal.supportsText = true;
    edgeMultimodal.supportsImage = true;
    edgeMultimodal.supportsAudio = true;
    edgeMultimodal.isDefault = true;
    edgeMultimodal.status = ModelStatus::Available;
    m_models[edgeMultimodal.modelId] = edgeMultimodal;

    // ── Layer 3 Core Models (via OpenRouter) ─────────────
    ModelProfile coreFlash;
    coreFlash.modelId = "core.gemini-flash.v2";
    coreFlash.displayName = "Gemini Flash 2.0 (Core)";
    coreFlash.version = "2.0";
    coreFlash.providerId = "openrouter";
    coreFlash.executionLayer = AILayer::Layer3_Core;
    coreFlash.remoteModelName = "google/gemini-flash-1.5";
    coreFlash.capabilities = {
        AICapability::TextGeneration,
        AICapability::Reasoning,
        AICapability::Vision,
        AICapability::ImageUnderstanding,
        AICapability::OCR,
        AICapability::Summarization,
        AICapability::Translation,
        AICapability::ToolCalling,
        AICapability::Multimodal,
        AICapability::ContextAnalysis
    };
    coreFlash.expectedLatencyMs = 800;
    coreFlash.qualityClass = QualityClass::Balanced;
    coreFlash.privacyClass = ModelPrivacyClass::Cloud;
    coreFlash.supportsText = true;
    coreFlash.supportsImage = true;
    coreFlash.supportsStreaming = true;
    coreFlash.isDefault = true;
    coreFlash.status = ModelStatus::Available;
    m_models[coreFlash.modelId] = coreFlash;

    ModelProfile corePro;
    corePro.modelId = "core.gemini-pro.v2";
    corePro.displayName = "Gemini Pro 2.0 (Core Fallback)";
    corePro.version = "2.0";
    corePro.providerId = "openrouter";
    corePro.executionLayer = AILayer::Layer3_Core;
    corePro.remoteModelName = "google/gemini-pro-1.5";
    corePro.capabilities = {
        AICapability::TextGeneration,
        AICapability::Reasoning,
        AICapability::Vision,
        AICapability::ImageUnderstanding,
        AICapability::Summarization,
        AICapability::Translation,
        AICapability::ToolCalling,
        AICapability::Multimodal
    };
    corePro.expectedLatencyMs = 2000;
    corePro.qualityClass = QualityClass::High;
    corePro.privacyClass = ModelPrivacyClass::Cloud;
    corePro.supportsText = true;
    corePro.supportsImage = true;
    corePro.supportsStreaming = true;
    corePro.status = ModelStatus::Available;
    m_models[corePro.modelId] = corePro;
}

void ModelRegistry::registerModel(const ModelProfile& profile) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_models[profile.modelId] = profile;
}

const ModelProfile* ModelRegistry::getModel(const std::string& modelId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_models.find(modelId);
    return (it != m_models.end()) ? &it->second : nullptr;
}

std::vector<const ModelProfile*> ModelRegistry::findModels(AICapability cap) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<const ModelProfile*> result;
    for (const auto& [id, profile] : m_models) {
        const auto& caps = profile.capabilities;
        if (std::find(caps.begin(), caps.end(), cap) != caps.end()) {
            result.push_back(&profile);
        }
    }
    return result;
}

std::vector<const ModelProfile*> ModelRegistry::findModelsOnLayer(AILayer layer) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<const ModelProfile*> result;
    for (const auto& [id, profile] : m_models) {
        if (profile.executionLayer == layer) {
            result.push_back(&profile);
        }
    }
    return result;
}

std::vector<const ModelProfile*> ModelRegistry::findModelsForRequest(
    const std::vector<AICapability>& requiredCaps, AILayer layer) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<const ModelProfile*> result;
    for (const auto& [id, profile] : m_models) {
        if (profile.executionLayer != layer) continue;
        if (profile.status != ModelStatus::Available) continue;
        bool satisfies = true;
        for (const auto& cap : requiredCaps) {
            const auto& caps = profile.capabilities;
            if (std::find(caps.begin(), caps.end(), cap) == caps.end()) {
                satisfies = false;
                break;
            }
        }
        if (satisfies) result.push_back(&profile);
    }
    return result;
}

const ModelProfile* ModelRegistry::getDefaultForLayer(AILayer layer) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [id, profile] : m_models) {
        if (profile.executionLayer == layer && profile.isDefault &&
            profile.status == ModelStatus::Available) {
            return &profile;
        }
    }
    // Fallback: return first available on layer
    for (const auto& [id, profile] : m_models) {
        if (profile.executionLayer == layer && profile.status == ModelStatus::Available) {
            return &profile;
        }
    }
    return nullptr;
}

void ModelRegistry::setModelStatus(const std::string& modelId, ModelStatus status) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_models.find(modelId);
    if (it != m_models.end()) {
        it->second.status = status;
    }
}

std::vector<std::string> ModelRegistry::getAllModelIds() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<std::string> ids;
    for (const auto& [id, _] : m_models) {
        ids.push_back(id);
    }
    return ids;
}

} // namespace ai
} // namespace xros
