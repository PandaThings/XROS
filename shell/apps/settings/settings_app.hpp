#pragma once

#include "xros/sdk/app_base.hpp"
#include <string>

namespace xros {
namespace apps {

class SettingsApp : public sdk::AppBase {
public:
    sdk::AppManifest getManifest() const override {
        sdk::AppManifest m;
        m.appId = "com.aquesa.settings";
        m.displayName = "Spatial Settings";
        m.version = "1.0.0";
        m.windowMode = sdk::WindowMode::SpatialPanel;
        m.requestedPermissions = {services::PermissionScope::SystemControl};
        return m;
    }

    bool onInitialize(std::shared_ptr<sdk::AppContext> ctx) override {
        m_ctx = ctx;
        if (m_ctx) {
            m_ctx->setSetting("app.settings.last_open", "true");
        }
        return true;
    }

    void onUpdate(float deltaTimeSeconds) override {}
    void onRender() override {}
    void onPause() override {}
    void onResume() override {}
    void onShutdown() override {}
};

} // namespace apps
} // namespace xros
