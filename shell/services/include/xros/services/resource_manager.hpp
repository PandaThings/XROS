#pragma once

#include "xros/services/service_base.hpp"
#include <string>
#include <mutex>

namespace xros {
namespace services {

enum class WorkloadPriority {
    Background,
    Normal,
    High,
    RenderingXR // Highest priority - must never stall
};

struct ResourceStats {
    int cpuUsagePercent = 0;
    int ramUsagePercent = 0;
    float cpuTemperature = 0.0f;
    int batteryPercentage = 100;
    bool isThermalThrottling = false;
};

class ResourceManager : public IService {
public:
    static ResourceManager& get();

    std::string getName() const override { return "ResourceManager"; }
    std::vector<std::string> getDependencies() const override { return {}; }

    bool initialize() override;
    bool start() override;
    void stop() override;
    ServiceHealth getHealthStatus() const override { return ServiceHealth::Healthy; }
    std::string getStatusDetails() const override {
        auto stats = getStats();
        return "Temp: " + std::to_string(static_cast<int>(stats.cpuTemperature)) + "C, Battery: " + std::to_string(stats.batteryPercentage) + "%";
    }

    ResourceStats getStats() const;
    void auditSystemResources();

private:
    ResourceManager() = default;
    ~ResourceManager() = default;

    mutable std::mutex m_mutex;
    ResourceStats m_stats;
};

} // namespace services
} // namespace xros
