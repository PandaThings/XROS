#pragma once

#include "xros/sdk/manifest.hpp"
#include "xros/sdk/app_context.hpp"
#include <memory>

namespace xros {
namespace sdk {

class AppBase {
public:
    virtual ~AppBase() = default;

    virtual AppManifest getManifest() const = 0;

    virtual bool onInitialize(std::shared_ptr<AppContext> ctx) = 0;
    virtual void onUpdate(float deltaTimeSeconds) = 0;
    virtual void onRender() = 0;
    virtual void onPause() = 0;
    virtual void onResume() = 0;
    virtual void onShutdown() = 0;

    std::shared_ptr<AppContext> getContext() const { return m_ctx; }

protected:
    std::shared_ptr<AppContext> m_ctx;
};

} // namespace sdk
} // namespace xros
