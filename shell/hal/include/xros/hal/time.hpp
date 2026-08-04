#pragma once

#include <cstdint>

namespace xros {
namespace hal {

class ITimeService {
public:
    virtual ~ITimeService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Returns a monotonic timestamp in milliseconds
    virtual uint64_t getMonotonicTimeMs() const = 0;
    
    // Returns a monotonic timestamp in microseconds
    virtual uint64_t getMonotonicTimeUs() const = 0;

    // Sleeps the current thread for the specified milliseconds
    virtual void sleepMs(uint32_t ms) = 0;
};

} // namespace hal
} // namespace xros
