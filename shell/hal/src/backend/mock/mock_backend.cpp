#include "mock_backend.hpp"
#include <iostream>
#include <chrono>
#include <thread>
#include <cmath>

namespace xros {
namespace hal {

// --- Mock Implementations ---

class MockCamera : public ICameraService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    bool getFrame() override { return true; }
    void getResolution(int& width, int& height) override { width = 1280; height = 720; }
};

class MockDisplay : public IDisplayService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    int width() const override { return 1920; }
    int height() const override { return 1080; }
    float refreshRate() const override { return 60.0f; }
    void present() override {}
    void* getNativeWindowHandle() const override { return nullptr; }
    void* getNativeDisplayType() const override { return nullptr; }
};

class MockSensor : public ISensorService {
public:
    bool initialize() override {
        m_startTime = std::chrono::steady_clock::now();
        return true;
    }
    void shutdown() override {}

    // Simulated IMU oscillation for head-tracking simulation
    void getOrientation(float& x, float& y, float& z, float& w) override {
        auto now = std::chrono::steady_clock::now();
        float t = std::chrono::duration<float>(now - m_startTime).count();

        // Roll/pitch/yaw micro-oscillations
        float roll  = 0.05f * std::sin(t * 1.2f);
        float pitch = 0.03f * std::cos(t * 0.8f);
        float yaw   = 0.10f * std::sin(t * 0.5f);

        // Convert Euler (roll, pitch, yaw) to Quaternion (x, y, z, w)
        float cr = std::cos(roll * 0.5f);  float sr = std::sin(roll * 0.5f);
        float cp = std::cos(pitch * 0.5f); float sp = std::sin(pitch * 0.5f);
        float cy = std::cos(yaw * 0.5f);   float sy = std::sin(yaw * 0.5f);

        w = cr * cp * cy + sr * sp * sy;
        x = sr * cp * cy - cr * sp * sy;
        y = cr * sp * cy + sr * cp * sy;
        z = cr * cp * sy - sr * sp * cy;
    }

    void getAcceleration(float& x, float& y, float& z) override {
        auto now = std::chrono::steady_clock::now();
        float t = std::chrono::duration<float>(now - m_startTime).count();
        x = 0.02f * std::sin(t * 2.0f);
        y = -9.81f + 0.01f * std::cos(t * 1.5f); // Gravity + slight jitter
        z = 0.02f * std::cos(t * 2.0f);
    }

private:
    std::chrono::steady_clock::time_point m_startTime;
};

class MockInput : public IInputService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    bool pollEvent(InputEvent& event) override { return false; }
    int getMouseX() const override { return 960; }
    int getMouseY() const override { return 540; }
};

class MockAudio : public IAudioService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    void setMasterVolume(float volume) override { m_volume = volume; }
    float getMasterVolume() const override { return m_volume; }
    bool startMicrophoneCapture() override { return true; }
    void stopMicrophoneCapture() override {}
    bool isMicrophoneActive() const override { return false; }
    bool pollVoiceText(std::string& /*outText*/) override { return false; }
    float getMicAudioLevel() const override { return 0.0f; }
    void speakText(const std::string& /*text*/) override {}
    std::string getAudioDiagnosticString() const override { return "Mock Audio (Volume: 80%)"; }
private:
    float m_volume = 0.8f;
};

class MockPower : public IPowerService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    int getBatteryPercentage() const override { return 88; }
    bool isCharging() const override { return false; }
    float getCpuTemperature() const override { return 42.0f; }
};

class MockTime : public ITimeService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    uint64_t getMonotonicTimeMs() const override {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    uint64_t getMonotonicTimeUs() const override {
        return std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void sleepMs(uint32_t ms) override {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    }
};

class MockStorage : public IStorageService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    StorageInfo getStorageInfo(const std::string& path) const override {
        StorageInfo info;
        info.mountPath = path;
        info.totalBytes = 64ULL * 1024 * 1024 * 1024; // 64 GB
        info.freeBytes  = 32ULL * 1024 * 1024 * 1024; // 32 GB
        info.isReadOnly = false;
        return info;
    }
    bool isPathWritable(const std::string& path) const override { return true; }
};

class MockNetwork : public INetworkService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    NetworkState getNetworkState() const override {
        NetworkState state;
        state.isConnected = true;
        state.type = NetworkInterfaceType::Ethernet;
        state.ipAddress = "192.168.1.100";
        state.interfaceName = "eth0";
        return state;
    }
    bool isConnected() const override { return true; }
};

class MockCapabilities : public IHardwareCapabilityService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    DeviceCapabilities getCapabilities() const override {
        DeviceCapabilities caps;
        caps.platformName = "x86_64-mock-simulation";
        caps.hasCamera      = true;
        caps.hasIMU         = true;
        caps.hasDisplay     = true;
        caps.hasAudioInput  = true;
        caps.hasAudioOutput = true;
        caps.hasOpenXR      = true;
        caps.hasBattery     = true;
        caps.isSimulation   = true;
        return caps;
    }
    std::string getPlatformName() const override { return "x86_64-mock-simulation"; }
    bool isFeatureSupported(const std::string& featureName) const override { return true; }
};

// --- MockBackend Implementation ---

MockBackend::MockBackend() {
    m_camera       = std::make_unique<MockCamera>();
    m_display      = std::make_unique<MockDisplay>();
    m_sensor       = std::make_unique<MockSensor>();
    m_input        = std::make_unique<MockInput>();
    m_audio        = std::make_unique<MockAudio>();
    m_power        = std::make_unique<MockPower>();
    m_time         = std::make_unique<MockTime>();
    m_storage      = std::make_unique<MockStorage>();
    m_network      = std::make_unique<MockNetwork>();
    m_capabilities = std::make_unique<MockCapabilities>();
}

MockBackend::~MockBackend() = default;

bool MockBackend::initialize() {
    bool ok = true;
    ok &= m_camera->initialize();
    ok &= m_display->initialize();
    ok &= m_sensor->initialize();
    ok &= m_input->initialize();
    ok &= m_audio->initialize();
    ok &= m_power->initialize();
    ok &= m_time->initialize();
    ok &= m_storage->initialize();
    ok &= m_network->initialize();
    ok &= m_capabilities->initialize();
    std::cout << "MockBackend: initialized all simulation services.\n";
    return ok;
}

void MockBackend::shutdown() {
    m_capabilities->shutdown();
    m_network->shutdown();
    m_storage->shutdown();
    m_time->shutdown();
    m_power->shutdown();
    m_audio->shutdown();
    m_input->shutdown();
    m_sensor->shutdown();
    m_display->shutdown();
    m_camera->shutdown();
    std::cout << "MockBackend: shutdown complete.\n";
}

ICameraService*             MockBackend::getCameraService()     { return m_camera.get(); }
IDisplayService*            MockBackend::getDisplayService()    { return m_display.get(); }
ISensorService*             MockBackend::getSensorService()     { return m_sensor.get(); }
IInputService*              MockBackend::getInputService()      { return m_input.get(); }
IAudioService*              MockBackend::getAudioService()      { return m_audio.get(); }
IPowerService*              MockBackend::getPowerService()      { return m_power.get(); }
ITimeService*               MockBackend::getTimeService()       { return m_time.get(); }
IStorageService*            MockBackend::getStorageService()    { return m_storage.get(); }
INetworkService*            MockBackend::getNetworkService()    { return m_network.get(); }
IHardwareCapabilityService* MockBackend::getCapabilityService() { return m_capabilities.get(); }

} // namespace hal
} // namespace xros
