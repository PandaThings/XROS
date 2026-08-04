#pragma once

namespace xros {
namespace hal {

class IAudioService {
public:
    virtual ~IAudioService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Placeholder APIs
    virtual void setMasterVolume(float volume) = 0;
    virtual float getMasterVolume() const = 0;
};

} // namespace hal
} // namespace xros
