#pragma once

#include "xros/ai/ai_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <algorithm>

// ============================================================
//  UNI AI — Capability Registry
//  Maps capabilities to layers and models
// ============================================================

namespace xros {
namespace ai {

struct CapabilityRecord {
    AICapability capability;
    std::vector<AILayer> supportedLayers;       // Which layers can satisfy it
    bool requiresNetwork = false;               // Needs internet
    bool requiresCamera = false;                // Needs camera permission
    bool requiresMicrophone = false;            // Needs microphone permission
    std::string description;
};

class CapabilityRegistry {
public:
    static CapabilityRegistry& get();

    void initialize();

    bool isCapabilitySupported(AICapability cap) const;
    bool isCapabilityAvailableOnLayer(AICapability cap, AILayer layer) const;
    std::vector<AILayer> getLayersForCapability(AICapability cap) const;
    std::vector<AICapability> getCapabilitiesForLayer(AILayer layer) const;
    const CapabilityRecord* getRecord(AICapability cap) const;

    void registerCapability(const CapabilityRecord& record);

private:
    CapabilityRegistry() = default;
    mutable std::mutex m_mutex;
    std::map<AICapability, CapabilityRecord> m_records;
};

} // namespace ai
} // namespace xros
