#pragma once

#include "xros/hal/backend.hpp"
#include <memory>

namespace xros {
namespace hal {

class LinuxBackend : public IBackend {
public:
    LinuxBackend();
    virtual ~LinuxBackend();

    bool initialize() override;
    void shutdown() override;

    ICameraService*  getCameraService() override;
    IDisplayService* getDisplayService() override;
    ISensorService*  getSensorService() override;
    IInputService*   getInputService() override;
    IAudioService*   getAudioService() override;
    IPowerService*   getPowerService() override;
    ITimeService*    getTimeService() override;

private:
    std::unique_ptr<ICameraService>  m_camera;
    std::unique_ptr<IDisplayService> m_display;
    std::unique_ptr<ISensorService>  m_sensor;
    std::unique_ptr<IInputService>   m_input;
    std::unique_ptr<IAudioService>   m_audio;
    std::unique_ptr<IPowerService>   m_power;
    std::unique_ptr<ITimeService>    m_time;
};

} // namespace hal
} // namespace xros
