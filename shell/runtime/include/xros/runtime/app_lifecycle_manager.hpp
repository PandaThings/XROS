#pragma once

#include "xros/sdk/app_base.hpp"
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <mutex>

namespace xros {
namespace runtime {

enum class AppState {
    Unloaded,
    Loaded,
    Initializing,
    Running,
    Background,
    Suspended,
    Terminated
};

struct AppInstance {
    std::string appId;
    std::shared_ptr<sdk::AppBase> appPtr;
    std::shared_ptr<sdk::AppContext> contextPtr;
    AppState state = AppState::Unloaded;
    float positionX = 0.0f;
    float positionY = 0.0f;
    float positionZ = -2.0f; // 2 meters in front by default
};

class AppLifecycleManager {
public:
    static AppLifecycleManager& get();

    bool registerApp(std::shared_ptr<sdk::AppBase> app);
    bool launchApp(const std::string& appId);
    bool pauseApp(const std::string& appId);
    bool resumeApp(const std::string& appId);
    bool terminateApp(const std::string& appId);

    void updateAllApps(float deltaTimeSeconds);
    void renderAllApps();

    AppState getAppState(const std::string& appId) const;
    std::vector<AppInstance> getActiveAppInstances() const;

private:
    AppLifecycleManager() = default;
    ~AppLifecycleManager() = default;

    mutable std::mutex m_mutex;
    std::map<std::string, AppInstance> m_apps;
};

} // namespace runtime
} // namespace xros
