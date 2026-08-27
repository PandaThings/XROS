#include "xros/ai/capability_registry.hpp"
#include <algorithm>

namespace xros {
namespace ai {

CapabilityRegistry& CapabilityRegistry::get() {
    static CapabilityRegistry instance;
    return instance;
}

void CapabilityRegistry::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_records.clear();

    // TEXT_GENERATION: all layers
    registerCapability({ AICapability::TextGeneration,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core },
        false, false, false, "Generate natural language text responses" });

    // REASONING: Layer 2 & 3 preferred; Layer 1 limited
    registerCapability({ AICapability::Reasoning,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core },
        false, false, false, "Complex reasoning and logical deduction" });

    // VISION: all layers (with escalation for quality)
    registerCapability({ AICapability::Vision,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core },
        false, true, false, "Image and camera frame understanding" });

    // OCR: all layers
    registerCapability({ AICapability::OCR,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core },
        false, true, false, "Optical character recognition from images" });

    // OBJECT_DETECTION: Layer 1 & 2 (local vision models)
    registerCapability({ AICapability::ObjectDetection,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge },
        false, true, false, "Detect and classify objects in images" });

    // IMAGE_UNDERSTANDING: Layer 2 & 3 (needs larger models)
    registerCapability({ AICapability::ImageUnderstanding,
        { AILayer::Layer2_Edge, AILayer::Layer3_Core },
        true, true, false, "Deep semantic image understanding" });

    // SPEECH_TO_TEXT: Layer 1 preferred
    registerCapability({ AICapability::SpeechToText,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core },
        false, false, true, "Convert spoken audio to text" });

    // TEXT_TO_SPEECH: Layer 1 & 2
    registerCapability({ AICapability::TextToSpeech,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge },
        false, false, false, "Convert text to spoken audio" });

    // EMBEDDING: Layer 1 & 3
    registerCapability({ AICapability::Embedding,
        { AILayer::Layer1_Local, AILayer::Layer3_Core },
        false, false, false, "Generate semantic text embeddings" });

    // TRANSLATION: Layer 2 & 3
    registerCapability({ AICapability::Translation,
        { AILayer::Layer2_Edge, AILayer::Layer3_Core },
        true, false, false, "Translate text between languages" });

    // SUMMARIZATION: all layers
    registerCapability({ AICapability::Summarization,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core },
        false, false, false, "Summarize long text" });

    // CLASSIFICATION: Layer 1 preferred
    registerCapability({ AICapability::Classification,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge },
        false, false, false, "Classify input into categories" });

    // TOOL_CALLING: Layer 3 primary, Layer 2 supported
    registerCapability({ AICapability::ToolCalling,
        { AILayer::Layer2_Edge, AILayer::Layer3_Core },
        true, false, false, "AI-driven structured tool/function calling" });

    // MULTIMODAL: Layer 2 & 3
    registerCapability({ AICapability::Multimodal,
        { AILayer::Layer2_Edge, AILayer::Layer3_Core },
        true, true, true, "Combined text, image, audio understanding" });

    // LOCAL_COMMAND: Layer 1 only
    registerCapability({ AICapability::LocalCommand,
        { AILayer::Layer1_Local },
        false, false, false, "Parse and execute simple local OS commands" });

    // CONTEXT_ANALYSIS: all layers
    registerCapability({ AICapability::ContextAnalysis,
        { AILayer::Layer1_Local, AILayer::Layer2_Edge, AILayer::Layer3_Core },
        false, false, false, "Analyze device/session context" });
}

void CapabilityRegistry::registerCapability(const CapabilityRecord& record) {
    // Called from initialize (already locked) or from tests (no external lock)
    m_records[record.capability] = record;
}

bool CapabilityRegistry::isCapabilitySupported(AICapability cap) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_records.count(cap) > 0;
}

bool CapabilityRegistry::isCapabilityAvailableOnLayer(AICapability cap, AILayer layer) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_records.find(cap);
    if (it == m_records.end()) return false;
    const auto& layers = it->second.supportedLayers;
    return std::find(layers.begin(), layers.end(), layer) != layers.end();
}

std::vector<AILayer> CapabilityRegistry::getLayersForCapability(AICapability cap) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_records.find(cap);
    if (it == m_records.end()) return {};
    return it->second.supportedLayers;
}

std::vector<AICapability> CapabilityRegistry::getCapabilitiesForLayer(AILayer layer) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<AICapability> result;
    for (const auto& [cap, record] : m_records) {
        const auto& layers = record.supportedLayers;
        if (std::find(layers.begin(), layers.end(), layer) != layers.end()) {
            result.push_back(cap);
        }
    }
    return result;
}

const CapabilityRecord* CapabilityRegistry::getRecord(AICapability cap) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_records.find(cap);
    return (it != m_records.end()) ? &it->second : nullptr;
}

} // namespace ai
} // namespace xros
