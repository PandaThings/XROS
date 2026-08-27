#include "xros/runtime/app_lifecycle_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/services/permission_manager.hpp"
#include "xros/hal/logger.hpp"

namespace xros {
namespace runtime {

AppLifecycleManager& AppLifecycleManager::get() {
    static AppLifecycleManager instance;
    return instance;
}

bool AppLifecycleManager::registerApp(std::shared_ptr<sdk::AppBase> app) {
    if (!app) return false;
    auto manifest = app->getManifest();
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_apps.find(manifest.appId) != m_apps.end()) {
        hal::Logger::get().warning("Runtime", "App already registered: " + manifest.appId);
        return false;
    }

    AppInstance inst;
    inst.appId = manifest.appId;
    inst.appPtr = app;
    inst.contextPtr = std::make_shared<sdk::AppContext>(manifest.appId);
    inst.state = AppState::Loaded;

    m_apps[manifest.appId] = inst;
    hal::Logger::get().info("Runtime", "Registered application: " + manifest.displayName + " (" + manifest.appId + ")");
    return true;
}

bool AppLifecycleManager::launchApp(const std::string& appId) {
    std::shared_ptr<sdk::AppBase> appPtr;
    std::shared_ptr<sdk::AppContext> ctxPtr;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_apps.find(appId);
        if (it == m_apps.end()) {
            hal::Logger::get().error("Runtime", "App not found for launch: " + appId);
            return false;
        }

        auto manifest = it->second.appPtr->getManifest();
        // Permission Validation
        for (const auto& scope : manifest.requestedPermissions) {
            if (services::PermissionManager::get().checkPermission(appId, scope) == services::PermissionState::Denied) {
                hal::Logger::get().warning("Runtime", "Launch denied due to permission: " + appId);
                return false;
            }
        }

        it->second.state = AppState::Initializing;
        appPtr = it->second.appPtr;
        ctxPtr = it->second.contextPtr;
    }

    if (!appPtr->onInitialize(ctxPtr)) {
        hal::Logger::get().error("Runtime", "App onInitialize failed for: " + appId);
        std::lock_guard<std::mutex> lock(m_mutex);
        m_apps[appId].state = AppState::Terminated;
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_apps[appId].state = AppState::Running;
    }

    hal::Logger::get().info("Runtime", "Launched application: " + appId);
    services::EventBus::get().publish(services::EventType::AppStateChanged, "Runtime", "Launched:" + appId);
    return true;
}

bool AppLifecycleManager::pauseApp(const std::string& appId) {
    std::shared_ptr<sdk::AppBase> appPtr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_apps.find(appId);
        if (it == m_apps.end() || it->second.state != AppState::Running) return false;
        it->second.state = AppState::Background;
        appPtr = it->second.appPtr;
    }

    if (appPtr) appPtr->onPause();
    hal::Logger::get().info("Runtime", "Paused application: " + appId);
    services::EventBus::get().publish(services::EventType::AppStateChanged, "Runtime", "Paused:" + appId);
    return true;
}

bool AppLifecycleManager::resumeApp(const std::string& appId) {
    std::shared_ptr<sdk::AppBase> appPtr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_apps.find(appId);
        if (it == m_apps.end() || it->second.state != AppState::Background) return false;
        it->second.state = AppState::Running;
        appPtr = it->second.appPtr;
    }

    if (appPtr) appPtr->onResume();
    hal::Logger::get().info("Runtime", "Resumed application: " + appId);
    services::EventBus::get().publish(services::EventType::AppStateChanged, "Runtime", "Resumed:" + appId);
    return true;
}

bool AppLifecycleManager::terminateApp(const std::string& appId) {
    std::shared_ptr<sdk::AppBase> appPtr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_apps.find(appId);
        if (it == m_apps.end()) return false;
        it->second.state = AppState::Terminated;
        appPtr = it->second.appPtr;
    }

    if (appPtr) appPtr->onShutdown();
    hal::Logger::get().info("Runtime", "Terminated application: " + appId);
    services::EventBus::get().publish(services::EventType::AppStateChanged, "Runtime", "Terminated:" + appId);
    return true;
}

void AppLifecycleManager::updateAllApps(float deltaTimeSeconds) {
    std::vector<std::shared_ptr<sdk::AppBase>> runningApps;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (const auto& [id, inst] : m_apps) {
            if (inst.state == AppState::Running) {
                runningApps.push_back(inst.appPtr);
            }
        }
    }

    for (auto& app : runningApps) {
        if (app) app->onUpdate(deltaTimeSeconds);
    }
}

void AppLifecycleManager::renderAllApps() {
    std::vector<std::shared_ptr<sdk::AppBase>> visibleApps;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (const auto& [id, inst] : m_apps) {
            if (inst.state == AppState::Running || inst.state == AppState::Background) {
                visibleApps.push_back(inst.appPtr);
            }
        }
    }

    for (auto& app : visibleApps) {
        if (app) app->onRender();
    }
}

AppState AppLifecycleManager::getAppState(const std::string& appId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_apps.find(appId);
    return (it != m_apps.end()) ? it->second.state : AppState::Unloaded;
}

std::vector<AppInstance> AppLifecycleManager::getActiveAppInstances() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<AppInstance> instances;
    for (const auto& [id, inst] : m_apps) {
        instances.push_back(inst);
    }
    return instances;
}

} // namespace runtime
} // namespace xros
