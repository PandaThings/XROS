#pragma once

namespace xros {
namespace hal {

class ISensorService {
public:
    virtual ~ISensorService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Placeholder APIs for IMU
    virtual void getOrientation(float& x, float& y, float& z, float& w) = 0;
    virtual void getAcceleration(float& x, float& y, float& z) = 0;
};

} // namespace hal
} // namespace xros
