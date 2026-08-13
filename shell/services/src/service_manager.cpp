#include "xros/services/service_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/hal/logger.hpp"
#include <algorithm>
#include <set>

namespace xros {
namespace services {

ServiceManager& ServiceManager::get() {
    static ServiceManager instance;
    return instance;
}

bool ServiceManager::registerService(std::shared_ptr<IService> service) {
    if (!service) return false;
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string name = service->getName();
    if (m_servicesMap.find(name) != m_servicesMap.end()) {
        hal::Logger::get().warning("ServiceManager", "Service already registered: " + name);
        return false;
    }

    m_servicesMap[name] = service;
    hal::Logger::get().info("ServiceManager", "Registered system service: " + name);
    return true;
}

std::vector<std::shared_ptr<IService>> ServiceManager::resolveDependencyOrder() const {
    std::vector<std::shared_ptr<IService>> ordered;
    std::set<std::string> visited;

    std::function<void(std::shared_ptr<IService>)> visit = [&](std::shared_ptr<IService> svc) {
        if (!svc) return;
        std::string name = svc->getName();
        if (visited.count(name)) return;

        visited.insert(name);
        for (const auto& depName : svc->getDependencies()) {
            auto it = m_servicesMap.find(depName);
            if (it != m_servicesMap.end()) {
                visit(it->second);
            }
        }
        ordered.push_back(svc);
    };

    for (const auto& [name, svc] : m_servicesMap) {
        visit(svc);
    }
    return ordered;
}

bool ServiceManager::startAllServices() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_orderedServices = resolveDependencyOrder();

    hal::Logger::get().info("ServiceManager", "Starting " + std::to_string(m_orderedServices.size()) + " system services...");

    bool allSuccess = true;
    for (auto& svc : m_orderedServices) {
        std::string name = svc->getName();
        hal::Logger::get().info("ServiceManager", "Initializing service: " + name);
        if (!svc->initialize()) {
            hal::Logger::get().error("ServiceManager", "Failed to initialize service: " + name);
            allSuccess = false;
            continue;
        }

        hal::Logger::get().info("ServiceManager", "Starting service: " + name);
        if (!svc->start()) {
            hal::Logger::get().error("ServiceManager", "Failed to start service: " + name);
            allSuccess = false;
            continue;
        }

        EventBus::get().publish(EventType::ServiceStateChanged, name, "Started");
    }

    m_allStarted = allSuccess;
    hal::Logger::get().info("ServiceManager", "All system services started (" + std::string(allSuccess ? "SUCCESS" : "DEGRADED") + ").");
    return allSuccess;
}

void ServiceManager::stopAllServices() {
    std::lock_guard<std::mutex> lock(m_mutex);
    hal::Logger::get().info("ServiceManager", "Stopping system services in reverse order...");

    for (auto it = m_orderedServices.rbegin(); it != m_orderedServices.rend(); ++it) {
        std::string name = (*it)->getName();
        hal::Logger::get().info("ServiceManager", "Stopping service: " + name);
        (*it)->stop();
        EventBus::get().publish(EventType::ServiceStateChanged, name, "Stopped");
    }

    m_orderedServices.clear();
    m_allStarted = false;
    hal::Logger::get().info("ServiceManager", "All system services stopped.");
}

void ServiceManager::runSupervisorHealthCheck() {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& svc : m_orderedServices) {
        std::string name = svc->getName();
        ServiceHealth health = svc->getHealthStatus();

        if (health == ServiceHealth::Failed) {
            hal::Logger::get().critical("ServiceSupervisor", "Service failure detected on: " + name + "! Attempting recovery restart...");
            EventBus::get().publish(EventType::ServiceStateChanged, name, "Failed:AttemptingRestart");

            if (svc->restart()) {
                hal::Logger::get().info("ServiceSupervisor", "Successfully recovered service: " + name);
                EventBus::get().publish(EventType::ServiceStateChanged, name, "Recovered");
            } else {
                hal::Logger::get().critical("ServiceSupervisor", "Service recovery failed for: " + name);
                EventBus::get().publish(EventType::ServiceStateChanged, name, "RecoveryFailed");
            }
        }
    }
}

std::shared_ptr<IService> ServiceManager::getService(const std::string& name) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_servicesMap.find(name);
    return (it != m_servicesMap.end()) ? it->second : nullptr;
}

std::vector<ServiceStatusDetails> ServiceManager::getServicesStatusReport() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<ServiceStatusDetails> reports;
    for (const auto& svc : m_orderedServices) {
        reports.push_back({svc->getName(), svc->getHealthStatus(), svc->getStatusDetails()});
    }
    return reports;
}

} // namespace services
} // namespace xros
