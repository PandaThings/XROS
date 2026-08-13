#include "xros/services/services.hpp"
#include "xros/hal/device_manager.hpp"
#include <iostream>
#include <fstream>
#include <cassert>
#include <memory>

class TestService : public xros::services::IService {
public:
    std::string getName() const override { return "TestService"; }
    std::vector<std::string> getDependencies() const override { return {}; }
    bool initialize() override { m_healthy = true; return true; }
    bool start() override { return true; }
    void stop() override { m_healthy = false; }
    xros::services::ServiceHealth getHealthStatus() const override { return m_healthy ? xros::services::ServiceHealth::Healthy : xros::services::ServiceHealth::Failed; }
    std::string getStatusDetails() const override { return m_healthy ? "OK" : "FAILED"; }
    void triggerCrash() { m_healthy = false; }
private:
    bool m_healthy = true;
};

int main() {
    std::cout << "===========================================\n";
    std::cout << "   XROS SYSTEM SERVICES & IPC TESTS        \n";
    std::cout << "===========================================\n" << std::endl;

    {
        std::ofstream cfg("/tmp/test_services_cfg.toml");
        cfg << "backend = mock\n";
    }

    xros::hal::DeviceManager::get().initialize("/tmp/test_services_cfg.toml");

    std::cout << "[TEST 1] Testing EventBus Pub/Sub..." << std::endl;
    bool eventReceived = false;
    std::string receivedPayload;
    uint64_t subId = xros::services::EventBus::get().subscribe(
        xros::services::EventType::NotificationPushed,
        [&](const xros::services::Event& e) {
            eventReceived = true;
            receivedPayload = e.payload;
        }
    );
    xros::services::EventBus::get().publish(xros::services::EventType::NotificationPushed, "TestSender", "Payload123");
    assert(eventReceived);
    assert(receivedPayload == "Payload123");
    xros::services::EventBus::get().unsubscribe(subId);
    std::cout << "  ✓ EventBus Pub/Sub verified." << std::endl;

    std::cout << "[TEST 2.1] Getting StateManager..." << std::endl;
    auto& stateMgr = xros::services::SystemStateManager::get();
    std::cout << "[TEST 2.2] Setting State..." << std::endl;
    stateMgr.setState(xros::services::SystemState::Initializing, "Boot sequence");
    std::cout << "[TEST 2.3] Checking State..." << std::endl;
    assert(stateMgr.getState() == xros::services::SystemState::Initializing);

    std::cout << "[TEST 2.4] Getting SessionManager..." << std::endl;
    auto& sessionMgr = xros::services::SessionManager::get();
    std::cout << "[TEST 2.5] Starting Session..." << std::endl;
    sessionMgr.startSession("usr_parthi", "Parthi");
    std::cout << "[TEST 2.6] Checking Active User..." << std::endl;
    assert(sessionMgr.getActiveUser().displayName == "Parthi");
    std::cout << "  ✓ System State & Session Management verified." << std::endl;

    std::cout << "[TEST 3] Testing Settings Manager..." << std::endl;
    auto& settings = xros::services::SettingsManager::get();
    settings.initialize();
    settings.setString("xr.resolution", "2560x1440");
    settings.setInt("ui.fps_target", 120);
    assert(settings.getString("xr.resolution") == "2560x1440");
    assert(settings.getInt("ui.fps_target") == 120);
    assert(settings.saveToFile("/tmp/xros_test_settings.json"));
    std::cout << "  ✓ Settings Manager verified." << std::endl;

    std::cout << "[TEST 4] Testing Notification Manager..." << std::endl;
    auto& notif = xros::services::NotificationManager::get();
    notif.initialize();
    uint64_t nId = notif.pushNotification("System", "Update Available", "XROS 1.0 is ready", xros::services::NotificationPriority::High);
    assert(nId > 0);
    assert(notif.getActiveNotifications().size() == 1);
    notif.dismissNotification(nId);
    assert(notif.getActiveNotifications().empty());
    std::cout << "  ✓ Notification Manager verified." << std::endl;

    std::cout << "[TEST 5] Testing Permission Manager..." << std::endl;
    auto& perm = xros::services::PermissionManager::get();
    perm.initialize();
    assert(perm.checkPermission("system.xros.shell", xros::services::PermissionScope::Camera) == xros::services::PermissionState::Granted);
    perm.denyPermission("test.app.sample", xros::services::PermissionScope::Camera);
    assert(perm.checkPermission("test.app.sample", xros::services::PermissionScope::Camera) == xros::services::PermissionState::Denied);
    std::cout << "  ✓ Permission Manager verified." << std::endl;

    std::cout << "[TEST 6] Testing Resource & Identity Managers..." << std::endl;
    auto& res = xros::services::ResourceManager::get();
    res.initialize();
    auto rStats = res.getStats();
    std::cout << "  Resource Audit - Battery: " << rStats.batteryPercentage << "%, CPU Temp: " << rStats.cpuTemperature << " C" << std::endl;

    auto& idMgr = xros::services::IdentityManager::get();
    idMgr.initialize();
    std::cout << "  Device ID: " << idMgr.getDeviceId() << std::endl;
    assert(!idMgr.getDeviceId().empty());
    std::cout << "  ✓ Resource & Identity Managers verified." << std::endl;

    std::cout << "[TEST 7] Testing ServiceManager Supervisor Recovery..." << std::endl;
    auto& svcMgr = xros::services::ServiceManager::get();
    auto testSvc = std::make_shared<TestService>();
    svcMgr.registerService(testSvc);
    svcMgr.startAllServices();
    assert(testSvc->getHealthStatus() == xros::services::ServiceHealth::Healthy);

    testSvc->triggerCrash();
    assert(testSvc->getHealthStatus() == xros::services::ServiceHealth::Failed);
    svcMgr.runSupervisorHealthCheck();
    assert(testSvc->getHealthStatus() == xros::services::ServiceHealth::Healthy);
    std::cout << "  ✓ ServiceManager Supervisor Recovery verified." << std::endl;

    svcMgr.stopAllServices();
    xros::hal::DeviceManager::get().shutdown();

    std::cout << "===========================================\n";
    std::cout << "  ALL SYSTEM SERVICES & IPC TESTS PASSED!  \n";
    std::cout << "===========================================\n" << std::endl;

    return 0;
}
