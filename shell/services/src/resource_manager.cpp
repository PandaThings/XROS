#include "xros/services/resource_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/hal/device_manager.hpp"
#include "xros/hal/logger.hpp"

namespace xros {
namespace services {

ResourceManager& ResourceManager::get() {
    static ResourceManager instance;
    return instance;
}

bool ResourceManager::initialize() {
    auditSystemResources();
    hal::Logger::get().info("ResourceManager", "ResourceManager initialized.");
    return true;
}

bool ResourceManager::start() { return true; }
void ResourceManager::stop() {}

ResourceStats ResourceManager::getStats() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_stats;
}

void ResourceManager::auditSystemResources() {
    auto* power = hal::DeviceManager::get().getPowerService();
    if (!power) return;

    float temp = power->getCpuTemperature();
    int battery = power->getBatteryPercentage();

    std::lock_guard<std::mutex> lock(m_mutex);
    m_stats.cpuTemperature = temp;
    m_stats.batteryPercentage = battery;
    m_stats.isThermalThrottling = (temp > 80.0f);

    if (temp > 75.0f) {
        hal::Logger::get().warning("ResourceManager", "High CPU Temperature detected: " + std::to_string(temp) + " C");
        EventBus::get().publish(EventType::ThermalWarning, "ResourceManager", std::to_string(temp));
    }

    if (battery <= 15 && !power->isCharging()) {
        hal::Logger::get().warning("ResourceManager", "Low Battery Warning: " + std::to_string(battery) + " %");
        EventBus::get().publish(EventType::BatteryLow, "ResourceManager", std::to_string(battery));
    }
}

} // namespace services
} // namespace xros
