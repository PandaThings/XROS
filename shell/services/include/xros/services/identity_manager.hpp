#pragma once

#include "xros/services/service_base.hpp"
#include <string>
#include <mutex>

namespace xros {
namespace services {

class IdentityManager : public IService {
public:
    static IdentityManager& get();

    std::string getName() const override { return "IdentityManager"; }
    std::vector<std::string> getDependencies() const override { return {}; }

    bool initialize() override;
    bool start() override;
    void stop() override;
    ServiceHealth getHealthStatus() const override { return ServiceHealth::Healthy; }
    std::string getStatusDetails() const override { return "Device ID: " + getDeviceId(); }

    std::string getDeviceId() const;
    std::string getSystemUuid() const;

private:
    IdentityManager() = default;
    ~IdentityManager() = default;

    mutable std::mutex m_mutex;
    std::string m_deviceId;
    std::string m_systemUuid;
};

} // namespace services
} // namespace xros
