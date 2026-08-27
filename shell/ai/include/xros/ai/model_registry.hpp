#pragma once

#include "xros/ai/ai_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <mutex>

// ============================================================
//  UNI AI — Model Registry
//  Every AI model descriptor and lookup interface
// ============================================================

namespace xros {
namespace ai {

enum class ModelStatus {
    Available,
    Loading,
    Loaded,
    Unloading,
    Unavailable,
    Error
};

struct ModelProfile {
    std::string modelId;                        // Unique ID e.g. "local.intent.small"
    std::string displayName;                    // Human-readable
    std::string version;
    std::string providerId;                     // "local", "openrouter", "edge"

    AILayer executionLayer = AILayer::Unknown;
    std::vector<AICapability> capabilities;

    // Resource & quality info
    uint64_t memoryRequirementBytes = 0;
    uint32_t expectedLatencyMs = 100;
    QualityClass qualityClass = QualityClass::Balanced;
    ModelPrivacyClass privacyClass = ModelPrivacyClass::DeviceLocal;

    // Multimodal support
    bool supportsText = true;
    bool supportsImage = false;
    bool supportsAudio = false;
    bool supportsStreaming = false;

    // State
    ModelStatus status = ModelStatus::Available;
    bool isDefault = false;                     // Default for its layer

    // For Core/Edge models — API model string (e.g., "google/gemini-flash-1.5")
    std::string remoteModelName;
};

class ModelRegistry {
public:
    static ModelRegistry& get();

    void initialize();

    void registerModel(const ModelProfile& profile);
    const ModelProfile* getModel(const std::string& modelId) const;
    std::vector<const ModelProfile*> findModels(AICapability cap) const;
    std::vector<const ModelProfile*> findModelsOnLayer(AILayer layer) const;
    std::vector<const ModelProfile*> findModelsForRequest(
        const std::vector<AICapability>& requiredCaps,
        AILayer layer) const;

    const ModelProfile* getDefaultForLayer(AILayer layer) const;
    void setModelStatus(const std::string& modelId, ModelStatus status);

    std::vector<std::string> getAllModelIds() const;

private:
    ModelRegistry() = default;
    mutable std::mutex m_mutex;
    std::map<std::string, ModelProfile> m_models;
};

} // namespace ai
} // namespace xros
