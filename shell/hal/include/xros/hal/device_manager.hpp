#pragma once

#include "backend.hpp"
#include <memory>
#include <string>

namespace xros {
namespace hal {

class DeviceManager {
public:
    static DeviceManager& get();

    // Initializes the HAL, parsing config and instantiating the appropriate backend.
    bool initialize(const std::string& configPath = "/etc/xros/config.toml");
    void shutdown();

    IBackend* getBackend() const { return m_backend.get(); }

    // Convenience accessors
    ICameraService*             getCameraService()     const { return m_backend ? m_backend->getCameraService()     : nullptr; }
    IDisplayService*            getDisplayService()    const { return m_backend ? m_backend->getDisplayService()    : nullptr; }
    ISensorService*             getSensorService()     const { return m_backend ? m_backend->getSensorService()     : nullptr; }
    IInputService*              getInputService()      const { return m_backend ? m_backend->getInputService()      : nullptr; }
    IAudioService*              getAudioService()      const { return m_backend ? m_backend->getAudioService()      : nullptr; }
    IPowerService*              getPowerService()      const { return m_backend ? m_backend->getPowerService()      : nullptr; }
    ITimeService*               getTimeService()       const { return m_backend ? m_backend->getTimeService()       : nullptr; }
    IStorageService*            getStorageService()    const { return m_backend ? m_backend->getStorageService()    : nullptr; }
    INetworkService*            getNetworkService()    const { return m_backend ? m_backend->getNetworkService()    : nullptr; }
    IHardwareCapabilityService* getCapabilityService() const { return m_backend ? m_backend->getCapabilityService() : nullptr; }

private:
    DeviceManager() = default;
    ~DeviceManager() = default;

    std::unique_ptr<IBackend> m_backend;
};

} // namespace hal
} // namespace xros
