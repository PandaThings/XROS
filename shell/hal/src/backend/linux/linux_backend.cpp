#include "linux_backend.hpp"
#include <iostream>
#include <SDL2/SDL.h>

#include <SDL2/SDL_syswm.h>

namespace xros {
namespace hal {

// For services not yet implemented via real Linux drivers, we fallback to simple stubs
class LinuxCameraStub : public ICameraService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    bool getFrame() override { return true; }
    void getResolution(int& width, int& height) override { width = 1280; height = 720; }
};

class LinuxDisplay : public IDisplayService {
public:
    bool initialize() override {
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
            std::cerr << "HAL Display: SDL_InitSubSystem failed: " << SDL_GetError() << "\n";
            return false;
        }

        uint32_t flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
        // Check for fullscreen config or default to something
        // For now, let's create a standard window
        m_window = SDL_CreateWindow(
            "XROS Shell",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            m_width, m_height,
            flags
        );

        return m_window != nullptr;
    }
    
    void shutdown() override {
        if (m_window) {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
    
    int width() const override { return m_width; }
    int height() const override { return m_height; }
    float refreshRate() const override { return 60.0f; }
    void present() override {}
    
    void* getNativeWindowHandle() const override {
        if (!m_window) return nullptr;
        SDL_SysWMinfo wmi;
        SDL_VERSION(&wmi.version);
        if (SDL_GetWindowWMInfo(m_window, &wmi)) {
#if defined(SDL_VIDEO_DRIVER_X11)
            return (void*)(uintptr_t)wmi.info.x11.window;
#elif defined(SDL_VIDEO_DRIVER_WAYLAND)
            return wmi.info.wl.surface;
#endif
        }
        return nullptr;
    }
    
    void* getNativeDisplayType() const override {
        if (!m_window) return nullptr;
        SDL_SysWMinfo wmi;
        SDL_VERSION(&wmi.version);
        if (SDL_GetWindowWMInfo(m_window, &wmi)) {
#if defined(SDL_VIDEO_DRIVER_X11)
            return wmi.info.x11.display;
#elif defined(SDL_VIDEO_DRIVER_WAYLAND)
            return wmi.info.wl.display;
#endif
        }
        return nullptr;
    }

private:
    SDL_Window* m_window = nullptr;
    int m_width = 1920;
    int m_height = 1080;
};

class LinuxSensorStub : public ISensorService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    void getOrientation(float& x, float& y, float& z, float& w) override { x=0; y=0; z=0; w=1; }
    void getAcceleration(float& x, float& y, float& z) override { x=0; y=-9.81f; z=0; }
};

class LinuxAudioStub : public IAudioService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    void setMasterVolume(float volume) override {}
    float getMasterVolume() const override { return 1.0f; }
};

class LinuxPowerStub : public IPowerService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    int getBatteryPercentage() const override { return 100; }
    bool isCharging() const override { return true; }
    float getCpuTemperature() const override { return 45.0f; }
};

class LinuxTime : public ITimeService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    uint64_t getMonotonicTimeMs() const override {
        return SDL_GetTicks64();
    }
    uint64_t getMonotonicTimeUs() const override {
        // SDL doesn't provide microsecond ticks directly, so we just multiply ms by 1000
        // In a real Linux time service we would use clock_gettime(CLOCK_MONOTONIC, ...)
        return SDL_GetTicks64() * 1000;
    }
    void sleepMs(uint32_t ms) override {
        SDL_Delay(ms);
    }
};

class LinuxInput : public IInputService {
public:
    bool initialize() override {
        return true; 
    }
    void shutdown() override {}
    
    bool pollEvent(InputEvent& event) override {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                event.action = InputAction::Quit;
                event.value = 1.0f;
                return true;
            }
            
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                event.value = 1.0f;
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: event.action = InputAction::Quit; return true;
                    case SDLK_F1:     event.action = InputAction::ToggleDiagnostics; return true;
                    case SDLK_UP:     event.action = InputAction::NavigateUp; return true;
                    case SDLK_DOWN:   event.action = InputAction::NavigateDown; return true;
                    case SDLK_LEFT:   event.action = InputAction::NavigateLeft; return true;
                    case SDLK_RIGHT:  event.action = InputAction::NavigateRight; return true;
                    case SDLK_RETURN: event.action = InputAction::Select; return true;
                    case SDLK_BACKSPACE: event.action = InputAction::Back; return true;
                }
            }
            
            if (e.type == SDL_MOUSEMOTION) {
                m_mouseX = e.motion.x;
                m_mouseY = e.motion.y;
            }
        }
        return false;
    }
    
    int getMouseX() const override { return m_mouseX; }
    int getMouseY() const override { return m_mouseY; }
    
private:
    int m_mouseX = 0;
    int m_mouseY = 0;
};

// --- LinuxBackend Implementation ---

LinuxBackend::LinuxBackend() {
    m_camera  = std::make_unique<LinuxCameraStub>();
    m_display = std::make_unique<LinuxDisplay>();
    m_sensor  = std::make_unique<LinuxSensorStub>();
    m_input   = std::make_unique<LinuxInput>();
    m_audio   = std::make_unique<LinuxAudioStub>();
    m_power   = std::make_unique<LinuxPowerStub>();
    m_time    = std::make_unique<LinuxTime>();
}

LinuxBackend::~LinuxBackend() = default;

bool LinuxBackend::initialize() {
    bool ok = true;
    ok &= m_display->initialize();
    ok &= m_input->initialize();
    ok &= m_time->initialize();
    std::cout << "LinuxBackend: initialized (" << (ok ? "success" : "failed") << ").\n";
    return ok;
}

void LinuxBackend::shutdown() {
    m_display->shutdown();
    m_input->shutdown();
    m_time->shutdown();
    std::cout << "LinuxBackend: shutdown.\n";
}

ICameraService*  LinuxBackend::getCameraService()  { return m_camera.get(); }
IDisplayService* LinuxBackend::getDisplayService() { return m_display.get(); }
ISensorService*  LinuxBackend::getSensorService()  { return m_sensor.get(); }
IInputService*   LinuxBackend::getInputService()   { return m_input.get(); }
IAudioService*   LinuxBackend::getAudioService()   { return m_audio.get(); }
IPowerService*   LinuxBackend::getPowerService()   { return m_power.get(); }
ITimeService*    LinuxBackend::getTimeService()    { return m_time.get(); }

} // namespace hal
} // namespace xros
