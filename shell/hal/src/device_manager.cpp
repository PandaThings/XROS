#include "xros/hal/device_manager.hpp"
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
    std::string backendType = "auto";

    // 1. Read Config
    std::ifstream configFile(configPath);
    if (configFile.is_open()) {
        std::string line;
        while (std::getline(configFile, line)) {
            // Very simple parser for backend=xxx
            if (line.find("backend") != std::string::npos) {
                auto pos = line.find("=");
                if (pos != std::string::npos) {
                    backendType = line.substr(pos + 1);
                    // trim spaces
                    backendType.erase(0, backendType.find_first_not_of(" \t\r\n"));
                    backendType.erase(backendType.find_last_not_of(" \t\r\n") + 1);
                }
            }
        }
    } else {
        std::cout << "HAL: Config file " << configPath << " not found, defaulting to auto.\n";
    }

    std::cout << "HAL: Requested backend: " << backendType << "\n";

    // 2. Auto Detect / Select Backend
    if (backendType == "auto") {
        // Simple auto-detect: try Linux, fallback to Mock
        // In a real scenario, this might probe /dev nodes. For now, default to Linux.
        backendType = "linux";
    }

    if (backendType == "linux") {
        std::cout << "HAL: Initializing Linux Backend...\n";
        m_backend = std::make_unique<LinuxBackend>();
    } else if (backendType == "mock") {
        std::cout << "HAL: Initializing Mock Backend...\n";
        m_backend = std::make_unique<MockBackend>();
    } else {
        std::cerr << "HAL: Unknown backend type: " << backendType << ", falling back to Mock.\n";
        m_backend = std::make_unique<MockBackend>();
    }

    if (!m_backend->initialize()) {
        std::cerr << "HAL: Backend initialization failed!\n";
        return false;
    }

    return true;
}

void DeviceManager::shutdown() {
    if (m_backend) {
        m_backend->shutdown();
        m_backend.reset();
    }
}

} // namespace hal
} // namespace xros
