#pragma once

#include "xros/services/service_base.hpp"
#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <map>

namespace xros {
namespace services {

struct ServiceStatusDetails {
    std::string name;
    ServiceHealth health;
    std::string details;
};

class ServiceManager {
public:
    static ServiceManager& get();

    // Register a service with the manager
    bool registerService(std::shared_ptr<IService> service);

    // Initialize & start all registered services according to dependency order
    bool startAllServices();

    // Stop all services in reverse order
    void stopAllServices();

    // Supervisor check loop
    void runSupervisorHealthCheck();

    // Query service status
    std::shared_ptr<IService> getService(const std::string& name) const;
    std::vector<ServiceStatusDetails> getServicesStatusReport() const;

private:
    ServiceManager() = default;
    ~ServiceManager() = default;

    std::vector<std::shared_ptr<IService>> resolveDependencyOrder() const;

    mutable std::mutex m_mutex;
    std::map<std::string, std::shared_ptr<IService>> m_servicesMap;
    std::vector<std::shared_ptr<IService>> m_orderedServices;
    bool m_allStarted = false;
};

} // namespace services
} // namespace xros
