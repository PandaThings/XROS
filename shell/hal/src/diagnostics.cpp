#include "xros/hal/diagnostics.hpp"
#include "xros/hal/device_manager.hpp"
#include <sstream>
#include <chrono>
#include <iomanip>

namespace xros {
namespace hal {

DiagnosticManager& DiagnosticManager::get() {
    static DiagnosticManager instance;
    return instance;
}

DiagnosticReport DiagnosticManager::generateReport() {
    DiagnosticReport report;
    auto& dm = DeviceManager::get();
    IBackend* backend = dm.getBackend();

    report.timestampMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();

    if (!backend) {
        report.backendName = "Uninitialized";
        report.platformName = "Unknown";
        return report;
    }

    if (auto* caps = dm.getCapabilityService()) {
        report.platformName = caps->getPlatformName();
    } else {
        report.platformName = "Generic Linux";
    }

    // Services matrix check
    auto checkService = [&](const std::string& name, bool healthy, const std::string& info) {
        report.services.push_back({name, healthy, info});
    };

    if (auto* display = dm.getDisplayService()) {
        checkService("DisplayService", display->width() > 0 && display->height() > 0,
                     std::to_string(display->width()) + "x" + std::to_string(display->height()) + " @" +
                     std::to_string(static_cast<int>(display->refreshRate())) + "Hz");
    } else {
        checkService("DisplayService", false, "Service Null");
    }

    if (auto* cam = dm.getCameraService()) {
        int w=0, h=0;
        cam->getResolution(w, h);
        checkService("CameraService", true, std::to_string(w) + "x" + std::to_string(h));
    } else {
        checkService("CameraService", false, "Service Null");
    }

    if (auto* sensor = dm.getSensorService()) {
        checkService("SensorService", true, "IMU active");
    } else {
        checkService("SensorService", false, "Service Null");
    }

    if (auto* input = dm.getInputService()) {
        checkService("InputService", true, "Keyboard/Mouse listening");
    } else {
        checkService("InputService", false, "Service Null");
    }

    if (auto* audio = dm.getAudioService()) {
        checkService("AudioService", true, "Volume: " + std::to_string(static_cast<int>(audio->getMasterVolume() * 100)) + "%");
    } else {
        checkService("AudioService", false, "Service Null");
    }

    if (auto* power = dm.getPowerService()) {
        report.batteryPercentage = power->getBatteryPercentage();
        report.cpuTemperature = power->getCpuTemperature();
        checkService("PowerService", true, "Battery: " + std::to_string(report.batteryPercentage) + "% Temp: " +
                     std::to_string(static_cast<int>(report.cpuTemperature)) + "°C");
    } else {
        checkService("PowerService", false, "Service Null");
    }

    if (auto* time = dm.getTimeService()) {
        checkService("TimeService", true, "Monotonic MS: " + std::to_string(time->getMonotonicTimeMs()));
    } else {
        checkService("TimeService", false, "Service Null");
    }

    if (auto* storage = dm.getStorageService()) {
        auto info = storage->getStorageInfo("/");
        report.freeStorageBytes = info.freeBytes;
        checkService("StorageService", true, "Free: " + std::to_string(info.freeBytes / (1024 * 1024)) + " MB");
    } else {
        checkService("StorageService", false, "Service Null");
    }

    if (auto* net = dm.getNetworkService()) {
        auto state = net->getNetworkState();
        report.networkConnected = state.isConnected;
        checkService("NetworkService", state.isConnected, "IP: " + state.ipAddress + " Dev: " + state.interfaceName);
    } else {
        checkService("NetworkService", false, "Service Null");
    }

    return report;
}

std::string DiagnosticManager::generateFormattedReport() {
    DiagnosticReport report = generateReport();
    std::ostringstream ss;
    ss << "=== AQUESA XROS HAL DIAGNOSTICS REPORT ===\n"
       << "Timestamp (ms): " << report.timestampMs << "\n"
       << "Platform:       " << report.platformName << "\n"
       << "CPU Temp:       " << report.cpuTemperature << " °C\n"
       << "Battery:        " << report.batteryPercentage << " %\n"
       << "Free Storage:   " << (report.freeStorageBytes / (1024 * 1024)) << " MB\n"
       << "Network Conn:   " << (report.networkConnected ? "CONNECTED" : "DISCONNECTED") << "\n"
       << "--- SUBSYSTEM HEALTH MATRIX ---\n";

    for (const auto& service : report.services) {
        ss << "  [" << (service.isHealthy ? "OK" : "FAIL") << "] "
           << std::left << std::setw(18) << service.serviceName
           << " : " << service.details << "\n";
    }
    ss << "===========================================";
    return ss.str();
}

} // namespace hal
} // namespace xros
