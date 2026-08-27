#pragma once

#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include "xros/services/service_base.hpp"
#include <memory>
#include <mutex>
#include <functional>
#include <string>
#include <vector>

// ============================================================
//  UNI AI — AIService
//  The top-level UNI AI platform registered as a native
//  XROS system service via ServiceManager.
//
//  This is the ONLY entry point applications should use.
//  All AI subsystems are managed internally here.
// ============================================================

namespace xros {
namespace ai {

class AIService : public xros::services::IService {
public:
    static AIService& get();

    // IService contract
    std::string getName() const override { return "UNI-AI"; }
    std::vector<std::string> getDependencies() const override {
        return {"SettingsManager", "PermissionManager", "NotificationManager", "ResourceManager"};
    }
    bool initialize() override { return start(); }
    bool start() override;
    void stop() override;
    xros::services::ServiceHealth getHealthStatus() const override {
        return m_started ? xros::services::ServiceHealth::Healthy : xros::services::ServiceHealth::Stopped;
    }
    std::string getStatusDetails() const override {
        return m_started ? "UNI AI Platform Operational" : "UNI AI Platform Stopped";
    }

    // --------------------------------------------------------
    // Public UNI API — for SDK apps and shell
    // --------------------------------------------------------

    // Simple text/command request (async — calls back on completion)
    void ask(const AIRequest& request,
             std::function<void(const AIResponse&)> onComplete);

    // Blocking synchronous request (for testing/internal use only)
    AIResponse askSync(const AIRequest& request);

    // Streaming text request
    void stream(const AIRequest& request,
                std::function<void(const AIStreamChunk&)> onChunk,
                std::function<void(const AIResponse&)> onComplete = nullptr);

    // Vision query (attach image to request input)
    void vision(const AIRequest& request,
                std::function<void(const AIResponse&)> onComplete);

    // Current AI state
    AIState getState() const;

    // Diagnostics summary
    std::string getDiagnosticReport() const;

    // Configuration — called from shell before start()
    void setApiKey(const std::string& key);      // Never logged
    void setRoutingPolicy(RoutingPolicy policy);

private:
    AIService() = default;

    mutable std::mutex m_mutex;
    AIState m_state = AIState::Idle;
    bool m_started = false;
    RoutingPolicy m_routingPolicy = RoutingPolicy::Balanced;
    std::string m_apiKey;

    void setState(AIState s);
    void publishAIStateEvent(AIState s);
};

} // namespace ai
} // namespace xros
