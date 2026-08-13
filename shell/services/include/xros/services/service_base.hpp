#pragma once

#include <string>
#include <vector>

namespace xros {
namespace services {

enum class ServiceHealth {
    Unknown,
    Starting,
    Healthy,
    Degraded,
    Failed,
    Stopped
};

class IService {
public:
    virtual ~IService() = default;

    virtual std::string getName() const = 0;
    virtual std::vector<std::string> getDependencies() const = 0;

    virtual bool initialize() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual bool restart() {
        stop();
        return start();
    }

    virtual ServiceHealth getHealthStatus() const = 0;
    virtual std::string getStatusDetails() const = 0;
};

} // namespace services
} // namespace xros
