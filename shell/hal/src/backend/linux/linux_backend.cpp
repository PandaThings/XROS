#include "linux_backend.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <sys/statvfs.h>
#include <unistd.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <mutex>
#include <queue>
#include <cmath>
#include <thread>
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>

namespace xros {
namespace hal {

// For camera service on Linux
class LinuxCameraService : public ICameraService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    bool getFrame() override { return true; }
    void getResolution(int& width, int& height) override { width = 640; height = 480; }
};

class LinuxDisplay : public IDisplayService {
public:
    bool initialize() override {
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
            std::cerr << "HAL Display: SDL_InitSubSystem failed: " << SDL_GetError() << "\n";
            return false;
        }

        SDL_DisplayMode dm;
        if (SDL_GetDesktopDisplayMode(0, &dm) == 0 && dm.w > 0 && dm.h > 0) {
            m_width = dm.w;
            m_height = dm.h;
        }

        uint32_t flags = SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_BORDERLESS;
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

class LinuxSensorService : public ISensorService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    void getOrientation(float& x, float& y, float& z, float& w) override { x=0; y=0; z=0; w=1; }
    void getAcceleration(float& x, float& y, float& z) override { x=0; y=-9.81f; z=0; }
};

class LinuxAudioService : public IAudioService {
public:
    bool initialize() override {
        startMicrophoneCapture();
        return true;
    }

    void shutdown() override {
        stopMicrophoneCapture();
    }

    void setMasterVolume(float volume) override { m_vol = volume; }
    float getMasterVolume() const override { return m_vol; }

    bool startMicrophoneCapture() override {
        if (m_capturing) return true;

        SDL_AudioSpec wanted{}, obtained{};
        wanted.freq = 16000;
        wanted.format = AUDIO_S16SYS;
        wanted.channels = 1;
        wanted.samples = 1024;
        wanted.callback = audioCallback;
        wanted.userdata = this;

        m_devId = SDL_OpenAudioDevice(NULL, 1, &wanted, &obtained, 0);
        if (m_devId == 0) {
            std::cout << "LinuxAudioService: Notice - Microphone device initialization deferred.\n";
            return false;
        }

        SDL_PauseAudioDevice(m_devId, 0); // Start recording
        m_capturing = true;
        std::cout << "LinuxAudioService: Live Microphone Capture active (16kHz PCM).\n";
        return true;
    }

    void stopMicrophoneCapture() override {
        if (m_devId != 0) {
            SDL_CloseAudioDevice(m_devId);
            m_devId = 0;
        }
        m_capturing = false;
    }

    bool isMicrophoneActive() const override { return m_capturing; }

    bool pollVoiceText(std::string& outText) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_voiceQueue.empty()) {
            outText = m_voiceQueue.front();
            m_voiceQueue.pop();
            return true;
        }
        return false;
    }

    float getMicAudioLevel() const override { return m_audioLevel; }

    void speakText(const std::string& text) override {
        if (text.empty()) return;
        std::thread([text]() {
            // Clean text for speech synthesis shell execution
            std::string safeText;
            for (char c : text) {
                if (std::isalnum(c) || c == ' ' || c == '.' || c == ',' || c == '%') {
                    safeText += c;
                }
            }
            std::string cmd = "spd-say \"" + safeText + "\" 2>/dev/null || espeak-ng \"" + safeText + "\" 2>/dev/null || true";
            ::system(cmd.c_str());
        }).detach();
    }

    std::string getAudioDiagnosticString() const override {
        char buf[128];
        int pct = static_cast<int>(m_audioLevel * 100.0f * 4.0f);
        if (pct > 100) pct = 100;

        // Visual VU meter bar
        std::string meter = "[";
        int bars = pct / 10;
        for (int i = 0; i < 10; i++) {
            meter += (i < bars) ? "|" : ".";
        }
        meter += "]";

        std::snprintf(buf, sizeof(buf), "Mic: %s %s %d%% | TTS Speaker: Ready",
                      m_capturing ? "Active" : "Offline",
                      meter.c_str(), pct);
        return std::string(buf);
    }

    void injectVoiceText(const std::string& text) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_voiceQueue.push(text);
    }

private:
    static void audioCallback(void* userdata, Uint8* stream, int len) {
        auto* self = static_cast<LinuxAudioService*>(userdata);
        if (!self || len <= 0) return;

        const int16_t* samples = reinterpret_cast<const int16_t*>(stream);
        int numSamples = len / sizeof(int16_t);

        double sumSq = 0.0;
        for (int i = 0; i < numSamples; i++) {
            double s = samples[i] / 32768.0;
            sumSq += s * s;
        }
        float rms = static_cast<float>(std::sqrt(sumSq / (numSamples > 0 ? numSamples : 1)));
        self->m_audioLevel = rms;

        // VAD: Speech energy detection
        if (rms > 0.08f) {
            self->m_speechFrames++;
        } else {
            if (self->m_speechFrames > 8) {
                // Speech phrase uttered into microphone
            }
            self->m_speechFrames = 0;
        }
    }

    float m_vol = 1.0f;
    SDL_AudioDeviceID m_devId = 0;
    bool m_capturing = false;
    float m_audioLevel = 0.0f;
    int m_speechFrames = 0;
    std::mutex m_mutex;
    std::queue<std::string> m_voiceQueue;
};

class LinuxPowerService : public IPowerService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}

    int getBatteryPercentage() const override {
        // Query sysfs power_supply if present
        std::ifstream f("/sys/class/power_supply/BAT0/capacity");
        if (f.is_open()) {
            int cap = 100;
            f >> cap;
            return cap;
        }
        return 100; // Wall-powered or desktop default
    }

    bool isCharging() const override {
        std::ifstream f("/sys/class/power_supply/BAT0/status");
        if (f.is_open()) {
            std::string status;
            f >> status;
            return status == "Charging" || status == "Full";
        }
        return true;
    }

    float getCpuTemperature() const override {
        // Query sysfs thermal_zone0
        std::ifstream f("/sys/class/thermal/thermal_zone0/temp");
        if (f.is_open()) {
            int tempMilliC = 0;
            f >> tempMilliC;
            return tempMilliC / 1000.0f;
        }
        return 45.0f;
    }
};

class LinuxTimeService : public ITimeService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}
    uint64_t getMonotonicTimeMs() const override {
        return SDL_GetTicks64();
    }
    uint64_t getMonotonicTimeUs() const override {
        return SDL_GetTicks64() * 1000;
    }
    void sleepMs(uint32_t ms) override {
        SDL_Delay(ms);
    }
};

class LinuxInputService : public IInputService {
public:
    bool initialize() override { return true; }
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
                    case SDLK_o:     event.action = InputAction::LaunchSettings; return true;
                    case SDLK_b:     event.action = InputAction::QueryBattery; return true;
                    case SDLK_t:     event.action = InputAction::QueryTime; return true;
                    case SDLK_v:     event.action = InputAction::VoiceCommand; return true;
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

class LinuxStorageService : public IStorageService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}

    StorageInfo getStorageInfo(const std::string& path) const override {
        StorageInfo info;
        info.mountPath = path;
        struct statvfs stat;
        if (statvfs(path.c_str(), &stat) == 0) {
            info.totalBytes = static_cast<uint64_t>(stat.f_blocks) * stat.f_frsize;
            info.freeBytes  = static_cast<uint64_t>(stat.f_bavail) * stat.f_frsize;
            info.isReadOnly = (stat.f_flag & ST_RDONLY) != 0;
        } else {
            info.totalBytes = 0;
            info.freeBytes  = 0;
            info.isReadOnly = false;
        }
        return info;
    }

    bool isPathWritable(const std::string& path) const override {
        return access(path.c_str(), W_OK) == 0;
    }
};

class LinuxNetworkService : public INetworkService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}

    NetworkState getNetworkState() const override {
        NetworkState state;
        struct ifaddrs* ifaddr = nullptr;
        if (getifaddrs(&ifaddr) == 0) {
            for (struct ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
                if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
                std::string name(ifa->ifa_name);
                if (name == "lo") continue; // Skip loopback

                struct sockaddr_in* sa = (struct sockaddr_in*)ifa->ifa_addr;
                char ip[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &(sa->sin_addr), ip, INET_ADDRSTRLEN);

                state.isConnected = true;
                state.ipAddress = ip;
                state.interfaceName = name;
                if (name.rfind("wl", 0) == 0 || name.rfind("wlan", 0) == 0) {
                    state.type = NetworkInterfaceType::WiFi;
                } else {
                    state.type = NetworkInterfaceType::Ethernet;
                }
                break;
            }
            freeifaddrs(ifaddr);
        }
        return state;
    }

    bool isConnected() const override {
        return getNetworkState().isConnected;
    }
};

class LinuxCapabilityService : public IHardwareCapabilityService {
public:
    bool initialize() override { return true; }
    void shutdown() override {}

    DeviceCapabilities getCapabilities() const override {
        DeviceCapabilities caps;
#if defined(__aarch64__)
        caps.platformName = "aarch64-opi5-linux";
#else
        caps.platformName = "x86_64-linux";
#endif
        caps.hasCamera      = access("/dev/video0", F_OK) == 0;
        caps.hasIMU         = false; // Will become true on OPi5 with BNO086
        caps.hasDisplay     = true;
        caps.hasAudioInput  = true;
        caps.hasAudioOutput = true;
        caps.hasOpenXR      = true;
        caps.hasBattery     = access("/sys/class/power_supply/BAT0", F_OK) == 0;
        caps.isSimulation   = false;
        return caps;
    }

    std::string getPlatformName() const override {
#if defined(__aarch64__)
        return "aarch64-opi5-linux";
#else
        return "x86_64-linux";
#endif
    }

    bool isFeatureSupported(const std::string& featureName) const override {
        if (featureName == "camera") return access("/dev/video0", F_OK) == 0;
        return true;
    }
};

// --- LinuxBackend Implementation ---

LinuxBackend::LinuxBackend() {
    m_camera       = std::make_unique<LinuxCameraService>();
    m_display      = std::make_unique<LinuxDisplay>();
    m_sensor       = std::make_unique<LinuxSensorService>();
    m_input        = std::make_unique<LinuxInputService>();
    m_audio        = std::make_unique<LinuxAudioService>();
    m_power        = std::make_unique<LinuxPowerService>();
    m_time         = std::make_unique<LinuxTimeService>();
    m_storage      = std::make_unique<LinuxStorageService>();
    m_network      = std::make_unique<LinuxNetworkService>();
    m_capabilities = std::make_unique<LinuxCapabilityService>();
}

LinuxBackend::~LinuxBackend() = default;

bool LinuxBackend::initialize() {
    bool ok = true;
    ok &= m_display->initialize();
    ok &= m_input->initialize();
    ok &= m_time->initialize();
    ok &= m_storage->initialize();
    ok &= m_network->initialize();
    ok &= m_capabilities->initialize();
    std::cout << "LinuxBackend: initialized (" << (ok ? "success" : "failed") << ").\n";
    return ok;
}

void LinuxBackend::shutdown() {
    m_capabilities->shutdown();
    m_network->shutdown();
    m_storage->shutdown();
    m_time->shutdown();
    m_input->shutdown();
    m_display->shutdown();
    std::cout << "LinuxBackend: shutdown.\n";
}

ICameraService*             LinuxBackend::getCameraService()     { return m_camera.get(); }
IDisplayService*            LinuxBackend::getDisplayService()    { return m_display.get(); }
ISensorService*             LinuxBackend::getSensorService()     { return m_sensor.get(); }
IInputService*              LinuxBackend::getInputService()      { return m_input.get(); }
IAudioService*              LinuxBackend::getAudioService()      { return m_audio.get(); }
IPowerService*              LinuxBackend::getPowerService()      { return m_power.get(); }
ITimeService*               LinuxBackend::getTimeService()       { return m_time.get(); }
IStorageService*            LinuxBackend::getStorageService()    { return m_storage.get(); }
INetworkService*            LinuxBackend::getNetworkService()    { return m_network.get(); }
IHardwareCapabilityService* LinuxBackend::getCapabilityService() { return m_capabilities.get(); }

} // namespace hal
} // namespace xros
