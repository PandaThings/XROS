#pragma once

#include <string>

namespace xros {
namespace hal {

struct DeviceCapabilities {
    std::string platformName;  // e.g. "x86_64-linux", "aarch64-opi5", "mock-simulation"
    bool hasCamera       = false;
    bool hasIMU          = false;
    bool hasDisplay      = false;
    bool hasAudioInput   = false;
    bool hasAudioOutput  = false;
    bool hasOpenXR       = false;
    bool hasBattery      = false;
    bool isSimulation    = false;
};

class IHardwareCapabilityService {
public:
    virtual ~IHardwareCapabilityService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    virtual DeviceCapabilities getCapabilities() const = 0;
    virtual std::string getPlatformName() const = 0;
    virtual bool isFeatureSupported(const std::string& featureName) const = 0;
};

} // namespace hal
} // namespace xros
