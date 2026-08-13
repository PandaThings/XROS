#include "xros/hal/device_manager.hpp"
#include "xros/hal/diagnostics.hpp"
#include "xros/hal/logger.hpp"
#include <iostream>
#include <fstream>
#include <cassert>
#include <cmath>

int main() {
    std::cout << "===========================================\n";
    std::cout << "   XROS HAL PLATFORM FOUNDATION TESTS      \n";
    std::cout << "===========================================\n";

    // 1. Create a temporary config file requesting mock backend
    {
        std::ofstream cfg("/tmp/xros_mock_test.toml");
        cfg << "backend = mock\n";
    }

    // Test 1: Initialize HAL with Mock Backend explicitly
    std::cout << "[TEST 1] Testing Explicit Mock Backend Initialization...\n";
    auto& dm = xros::hal::DeviceManager::get();
    bool initOk = dm.initialize("/tmp/xros_mock_test.toml");
    assert(initOk && "HAL initialization failed!");
    assert(dm.getBackend() != nullptr && "Backend handle is null!");
    std::cout << "  ✓ Mock Backend initialized successfully.\n";

    // Test 2: Hardware Capabilities in Mock Simulation
    std::cout << "[TEST 2] Testing Capabilities Service in Mock Mode...\n";
    auto* caps = dm.getCapabilityService();
    assert(caps != nullptr && "CapabilityService is null!");
    auto capData = caps->getCapabilities();
    std::cout << "  Platform Name: " << capData.platformName << "\n";
    std::cout << "  Has Display:   " << (capData.hasDisplay ? "YES" : "NO") << "\n";
    std::cout << "  Is Simulation: " << (capData.isSimulation ? "YES" : "NO") << "\n";
    assert(capData.isSimulation && "Expected isSimulation=true in Mock backend!");
    std::cout << "  ✓ Capabilities Service verified.\n";

    // Test 3: Time Service & Monotonic ticks
    std::cout << "[TEST 3] Testing Time Service...\n";
    auto* time = dm.getTimeService();
    assert(time != nullptr && "TimeService is null!");
    uint64_t t1 = time->getMonotonicTimeMs();
    time->sleepMs(50);
    uint64_t t2 = time->getMonotonicTimeMs();
    assert(t2 >= t1 + 40 && "Monotonic time tick delta too small!");
    std::cout << "  ✓ Time Service verified (delta: " << (t2 - t1) << " ms).\n";

    // Test 4: Sensor Service (IMU simulation)
    std::cout << "[TEST 4] Testing Sensor Service (IMU Simulation)...\n";
    auto* sensor = dm.getSensorService();
    assert(sensor != nullptr && "SensorService is null!");
    float qx=0, qy=0, qz=0, qw=1;
    float ax=0, ay=0, az=0;
    sensor->getOrientation(qx, qy, qz, qw);
    sensor->getAcceleration(ax, ay, az);
    float normSq = qx*qx + qy*qy + qz*qz + qw*qw;
    std::cout << "  IMU Quaternion: (" << qx << ", " << qy << ", " << qz << ", " << qw << ") [norm: " << std::sqrt(normSq) << "]\n";
    std::cout << "  IMU Acceleration: (" << ax << ", " << ay << ", " << az << ")\n";
    assert(std::abs(normSq - 1.0f) < 0.01f && "Quaternion normalization error!");
    std::cout << "  ✓ Sensor Service verified.\n";

    // Test 5: Storage & Network Services
    std::cout << "[TEST 5] Testing Storage & Network Services...\n";
    auto* storage = dm.getStorageService();
    assert(storage != nullptr && "StorageService is null!");
    auto sInfo = storage->getStorageInfo("/");
    std::cout << "  Free Storage: " << (sInfo.freeBytes / (1024 * 1024)) << " MB\n";

    auto* net = dm.getNetworkService();
    assert(net != nullptr && "NetworkService is null!");
    auto netState = net->getNetworkState();
    std::cout << "  Network State: " << (netState.isConnected ? "CONNECTED" : "DISCONNECTED") << " (" << netState.ipAddress << ")\n";
    assert(netState.isConnected && "Expected mock network to be connected!");
    std::cout << "  ✓ Storage & Network Services verified.\n";

    // Test 6: Diagnostics Matrix Report
    std::cout << "[TEST 6] Testing Diagnostic Report Generation...\n";
    std::string reportStr = xros::hal::DiagnosticManager::get().generateFormattedReport();
    std::cout << reportStr << "\n";
    assert(reportStr.find("SUBSYSTEM HEALTH MATRIX") != std::string::npos && "Diagnostic report output invalid!");
    std::cout << "  ✓ Diagnostic Manager verified.\n";

    // Test 7: Shutdown
    std::cout << "[TEST 7] Testing Shutdown...\n";
    dm.shutdown();
    assert(dm.getBackend() == nullptr && "Backend handle not reset after shutdown!");
    std::cout << "  ✓ Shutdown verified.\n";

    std::cout << "===========================================\n";
    std::cout << "   ALL XROS HAL TESTS PASSED SUCCESSFULLY! \n";
    std::cout << "===========================================\n";

    return 0;
}
