#include "xros/runtime/app_lifecycle_manager.hpp"
#include "xros/runtime/spatial_compositor.hpp"
#include "clock/clock_app.hpp"
#include "monitor/monitor_app.hpp"
#include "settings/settings_app.hpp"
#include "xros/hal/device_manager.hpp"
#include <iostream>
#include <fstream>
#include <cassert>
#include <memory>

int main() {
    std::cout << "===========================================\n";
    std::cout << "   XROS RUNTIME, SDK & SPATIAL UI TESTS    \n";
    std::cout << "===========================================\n";

    // 1. Config requesting mock backend
    {
        std::ofstream cfg("/tmp/test_runtime_cfg.toml");
        cfg << "backend = mock\n";
    }

    // Initialize HAL & Services
    xros::hal::DeviceManager::get().initialize("/tmp/test_runtime_cfg.toml");
    xros::services::SettingsManager::get().initialize();
    xros::services::PermissionManager::get().initialize();
    xros::services::NotificationManager::get().initialize();
    xros::services::ResourceManager::get().initialize();

    // Test 1: SDK App Instantiation & Manifest Validation
    std::cout << "[TEST 1] Testing SDK App Manifests...\n";
    auto clockApp = std::make_shared<xros::apps::ClockApp>();
    auto monitorApp = std::make_shared<xros::apps::SystemMonitorApp>();
    auto settingsApp = std::make_shared<xros::apps::SettingsApp>();

    assert(clockApp->getManifest().appId == "com.aquesa.clock");
    assert(monitorApp->getManifest().appId == "com.aquesa.systemmonitor");
    assert(settingsApp->getManifest().appId == "com.aquesa.settings");
    std::cout << "  ✓ SDK App Manifests verified.\n";

    // Test 2: App Registration & Lifecycle Launch
    std::cout << "[TEST 2] Testing App Registration & Launch Lifecycle...\n";
    auto& runtime = xros::runtime::AppLifecycleManager::get();
    assert(runtime.registerApp(clockApp));
    assert(runtime.registerApp(monitorApp));
    assert(runtime.registerApp(settingsApp));

    assert(runtime.launchApp("com.aquesa.clock"));
    assert(runtime.getAppState("com.aquesa.clock") == xros::runtime::AppState::Running);
    std::cout << "  ✓ App Launch Lifecycle verified.\n";

    // Test 3: App Update Loop Execution
    std::cout << "[TEST 3] Testing App Update Loop...\n";
    runtime.updateAllApps(0.016f); // simulate 16ms frame
    assert(clockApp->getTicks() > 0.0f && "Clock app update ticks failed!");
    std::cout << "  ✓ App Update Loop verified.\n";

    // Test 4: App Pause & Resume Transitions
    std::cout << "[TEST 4] Testing App Pause & Resume...\n";
    assert(runtime.pauseApp("com.aquesa.clock"));
    assert(runtime.getAppState("com.aquesa.clock") == xros::runtime::AppState::Background);
    assert(runtime.resumeApp("com.aquesa.clock"));
    assert(runtime.getAppState("com.aquesa.clock") == xros::runtime::AppState::Running);
    std::cout << "  ✓ App Pause & Resume verified.\n";

    // Test 5: Spatial Compositor 3D Window Management
    std::cout << "[TEST 5] Testing Spatial Compositor 3D Windowing...\n";
    auto& compositor = xros::runtime::SpatialCompositor::get();
    compositor.initialize();

    auto win1 = compositor.createWindow("com.aquesa.clock", 1.0f, 0.75f);
    auto win2 = compositor.createWindow("com.aquesa.systemmonitor", 1.2f, 0.8f);

    assert(!win1.windowId.empty() && !win2.windowId.empty());
    assert(compositor.getActiveWindows().size() == 2);

    compositor.setWindowPosition(win1.windowId, 0.5f, 0.0f, -1.8f);
    compositor.setFocusedWindow(win2.windowId);
    compositor.compositeFrame(1);
    std::cout << "  ✓ Spatial Compositor 3D Windowing verified.\n";

    // Test 6: Termination
    std::cout << "[TEST 6] Testing App Termination...\n";
    assert(runtime.terminateApp("com.aquesa.clock"));
    assert(runtime.getAppState("com.aquesa.clock") == xros::runtime::AppState::Terminated);
    std::cout << "  ✓ App Termination verified.\n";

    compositor.shutdown();
    xros::hal::DeviceManager::get().shutdown();

    std::cout << "===========================================\n";
    std::cout << "  ALL RUNTIME, SDK & COMPOSITOR TESTS PASSED! \n";
    std::cout << "===========================================\n";

    return 0;
}
