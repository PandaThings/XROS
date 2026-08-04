#pragma once

namespace xros {
namespace hal {

class IDisplayService {
public:
    virtual ~IDisplayService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    virtual int width() const = 0;
    virtual int height() const = 0;
    virtual float refreshRate() const = 0;
    
    virtual void present() = 0;

    // For graphics API initialization (e.g. bgfx PlatformData)
    virtual void* getNativeWindowHandle() const = 0;
    virtual void* getNativeDisplayType() const = 0;
};

} // namespace hal
} // namespace xros
