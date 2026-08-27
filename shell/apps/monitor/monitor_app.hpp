#pragma once

#include "xros/sdk/app_base.hpp"
#include <string>

namespace xros {
namespace apps {

class SystemMonitorApp : public sdk::AppBase {
public:
    sdk::AppManifest getManifest() const override {
        sdk::AppManifest m;
        m.appId = "com.aquesa.systemmonitor";
        m.displayName = "System Monitor";
        m.version = "1.0.0";
        m.windowMode = sdk::WindowMode::SpatialPanel;
        m.requestedPermissions = {services::PermissionScope::SystemControl};
        return m;
    }

    bool onInitialize(std::shared_ptr<sdk::AppContext> ctx) override {
        m_ctx = ctx;
        return true;
    }

    void onUpdate(float deltaTimeSeconds) override {
        if (m_ctx) {
            m_lastStats = m_ctx->getSystemResources();
        }
    }

    void onRender() override {}
    void onPause() override {}
    void onResume() override {}
    void onShutdown() override {}

    services::ResourceStats getLatestStats() const { return m_lastStats; }

private:
    services::ResourceStats m_lastStats;
};

} // namespace apps
} // namespace xros
