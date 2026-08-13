#pragma once

#include "xros/services/service_base.hpp"
#include <string>
#include <map>
#include <set>
#include <mutex>

namespace xros {
namespace services {

enum class PermissionScope {
    Camera,
    Microphone,
    Sensors,
    Location,
    Network,
    SystemControl
};

enum class PermissionState {
    Granted,
    Denied,
    Prompt
};

class PermissionManager : public IService {
public:
    static PermissionManager& get();

    std::string getName() const override { return "PermissionManager"; }
    std::vector<std::string> getDependencies() const override { return {}; }

    bool initialize() override;
    bool start() override;
    void stop() override;
    ServiceHealth getHealthStatus() const override { return ServiceHealth::Healthy; }
    std::string getStatusDetails() const override { return "Permission manager active."; }

    // Permission API
    PermissionState checkPermission(const std::string& appId, PermissionScope scope) const;
    void grantPermission(const std::string& appId, PermissionScope scope);
    void denyPermission(const std::string& appId, PermissionScope scope);

    std::string scopeToString(PermissionScope scope) const;

private:
    PermissionManager() = default;
    ~PermissionManager() = default;

    mutable std::mutex m_mutex;
    std::map<std::string, std::map<PermissionScope, PermissionState>> m_permissions;
};

} // namespace services
} // namespace xros
