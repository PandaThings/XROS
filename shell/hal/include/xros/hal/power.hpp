#pragma once

namespace xros {
namespace hal {

class IPowerService {
public:
    virtual ~IPowerService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Placeholder APIs
    virtual int getBatteryPercentage() const = 0;
    virtual bool isCharging() const = 0;
    virtual float getCpuTemperature() const = 0;
};

} // namespace hal
} // namespace xros
