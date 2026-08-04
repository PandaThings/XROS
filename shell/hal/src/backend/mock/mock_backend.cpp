#include "mock_backend.hpp"
#include <iostream>
#include <chrono>
#include <thread>

namespace xros {
namespace hal {

// --- Mock Implementations ---

class MockCamera : public ICameraService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    bool getFrame() override { return true; }
    void getResolution(int& width, int& height) override { width = 640; height = 480; }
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
    bool initialize() override { return true; }
    void shutdown() override {}
    void getOrientation(float& x, float& y, float& z, float& w) override { x=0; y=0; z=0; w=1; }
    void getAcceleration(float& x, float& y, float& z) override { x=0; y=-9.81f; z=0; }
};

class MockInput : public IInputService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    bool pollEvent(InputEvent& event) override { return false; }
    int getMouseX() const override { return 0; }
    int getMouseY() const override { return 0; }
};

class MockAudio : public IAudioService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    void setMasterVolume(float volume) override {}
    float getMasterVolume() const override { return 1.0f; }
};

class MockPower : public IPowerService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    int getBatteryPercentage() const override { return 100; }
    bool isCharging() const override { return true; }
    float getCpuTemperature() const override { return 45.0f; }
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

// --- MockBackend Implementation ---

MockBackend::MockBackend() {
    m_camera  = std::make_unique<MockCamera>();
    m_display = std::make_unique<MockDisplay>();
    m_sensor  = std::make_unique<MockSensor>();
    m_input   = std::make_unique<MockInput>();
    m_audio   = std::make_unique<MockAudio>();
    m_power   = std::make_unique<MockPower>();
    m_time    = std::make_unique<MockTime>();
}

MockBackend::~MockBackend() = default;

bool MockBackend::initialize() {
    std::cout << "MockBackend: initialized.\n";
    return true;
}

void MockBackend::shutdown() {
    std::cout << "MockBackend: shutdown.\n";
}

ICameraService*  MockBackend::getCameraService()  { return m_camera.get(); }
IDisplayService* MockBackend::getDisplayService() { return m_display.get(); }
ISensorService*  MockBackend::getSensorService()  { return m_sensor.get(); }
IInputService*   MockBackend::getInputService()   { return m_input.get(); }
IAudioService*   MockBackend::getAudioService()   { return m_audio.get(); }
IPowerService*   MockBackend::getPowerService()   { return m_power.get(); }
ITimeService*    MockBackend::getTimeService()    { return m_time.get(); }

} // namespace hal
} // namespace xros
