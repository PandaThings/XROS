#include "xros/hal/device_manager.hpp"
#include "xros/hal/logger.hpp"
#include "backend/mock/mock_backend.hpp"
#include "backend/linux/linux_backend.hpp"

#include <iostream>
#include <fstream>
#include <string>

namespace xros {
namespace hal {

DeviceManager& DeviceManager::get() {
    static DeviceManager instance;
    return instance;
}

bool DeviceManager::initialize(const std::string& configPath) {
    Logger::get().initialize("/tmp/xros.log", LogLevel::Info);
    Logger::get().info("HAL", "Initializing DeviceManager (config=" + configPath + ")");

    std::string backendType = "auto";

    // 1. Read Config
    std::ifstream configFile(configPath);
    if (configFile.is_open()) {
        std::string line;
        while (std::getline(configFile, line)) {
            if (line.find("backend") != std::string::npos) {
                auto pos = line.find("=");
                if (pos != std::string::npos) {
                    backendType = line.substr(pos + 1);
                    backendType.erase(0, backendType.find_first_not_of(" \t\r\n\"'"));
                    backendType.erase(backendType.find_last_not_of(" \t\r\n\"'") + 1);
                }
            }
        }
    } else {
        Logger::get().notice("HAL", "Config file " + configPath + " not found, defaulting backend to auto.");
    }

    Logger::get().info("HAL", "Selected backend mode: " + backendType);

    // 2. Auto Detect / Select Backend
    if (backendType == "auto") {
        backendType = "linux";
    }

    if (backendType == "linux") {
        Logger::get().info("HAL", "Instantiating LinuxBackend...");
        m_backend = std::make_unique<LinuxBackend>();
    } else if (backendType == "mock" || backendType == "simulation") {
        Logger::get().info("HAL", "Instantiating MockBackend (Simulation Mode)...");
        m_backend = std::make_unique<MockBackend>();
    } else {
        Logger::get().warning("HAL", "Unknown backend type '" + backendType + "', falling back to MockBackend.");
        m_backend = std::make_unique<MockBackend>();
    }

    if (!m_backend->initialize()) {
        Logger::get().critical("HAL", "Backend initialization failed!");
        return false;
    }

    Logger::get().info("HAL", "DeviceManager initialization complete.");
    return true;
}

void DeviceManager::shutdown() {
    if (m_backend) {
        Logger::get().info("HAL", "Shutting down HAL backend...");
        m_backend->shutdown();
        m_backend.reset();
    }
    Logger::get().shutdown();
}

} // namespace hal
} // namespace xros
