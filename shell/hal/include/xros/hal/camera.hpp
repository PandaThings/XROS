#pragma once

namespace xros {
namespace hal {

class ICameraService {
public:
    virtual ~ICameraService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Placeholder API
    virtual bool getFrame() = 0;
    virtual void getResolution(int& width, int& height) = 0;
};

} // namespace hal
} // namespace xros
