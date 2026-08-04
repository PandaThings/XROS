#pragma once

#include "camera.hpp"
#include "display.hpp"
#include "sensor.hpp"
#include "input.hpp"
#include "audio.hpp"
#include "power.hpp"
#include "time.hpp"

namespace xros {
namespace hal {

class IBackend {
public:
    virtual ~IBackend() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    virtual ICameraService*  getCameraService() = 0;
    virtual IDisplayService* getDisplayService() = 0;
    virtual ISensorService*  getSensorService() = 0;
    virtual IInputService*   getInputService() = 0;
    virtual IAudioService*   getAudioService() = 0;
    virtual IPowerService*   getPowerService() = 0;
    virtual ITimeService*    getTimeService() = 0;
};

} // namespace hal
} // namespace xros
