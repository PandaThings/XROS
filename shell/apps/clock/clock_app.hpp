#pragma once

#include "xros/sdk/app_base.hpp"
#include <string>

namespace xros {
namespace apps {

class ClockApp : public sdk::AppBase {
public:
    sdk::AppManifest getManifest() const override {
        sdk::AppManifest m;
        m.appId = "com.aquesa.clock";
        m.displayName = "Spatial Clock";
        m.version = "1.0.0";
        m.windowMode = sdk::WindowMode::SpatialPanel;
        m.requestedPermissions = {services::PermissionScope::Sensors};
        return m;
    }

    bool onInitialize(std::shared_ptr<sdk::AppContext> ctx) override {
        m_ctx = ctx;
        m_ctx->pushNotification("Spatial Clock", "Clock App Active", services::NotificationPriority::Low);
        return true;
    }

    void onUpdate(float deltaTimeSeconds) override {
        m_ticks += deltaTimeSeconds;
    }

    void onRender() override {}
    void onPause() override {}
    void onResume() override {}
    void onShutdown() override {}

    float getTicks() const { return m_ticks; }

private:
    float m_ticks = 0.0f;
};

} // namespace apps
} // namespace xros
