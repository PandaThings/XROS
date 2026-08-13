#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace xros {
namespace hal {

struct ServiceStatus {
    std::string serviceName;
    bool isHealthy = false;
    std::string details;
};

struct DiagnosticReport {
    std::string backendName;
    std::string platformName;
    uint64_t timestampMs = 0;
    std::vector<ServiceStatus> services;
    int batteryPercentage = 0;
    float cpuTemperature = 0.0f;
    uint64_t freeStorageBytes = 0;
    bool networkConnected = false;
};

class DiagnosticManager {
public:
    static DiagnosticManager& get();

    DiagnosticReport generateReport();
    std::string generateFormattedReport();
};

} // namespace hal
} // namespace xros
