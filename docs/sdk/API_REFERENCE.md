# Aquesa XROS SDK — Full API Reference
**Version**: 1.0 | **Platform**: XROS 1.0 | **Target**: aarch64-linux-gnu (Orange Pi 5 / RK3588S)

---

## Overview

The XROS SDK gives developers a clean, hardware-independent C++ API to build native spatial applications that run on Aquesa XROS. Applications access device capabilities exclusively through the SDK — never directly through Linux kernel APIs.

```
Application Code
      │
      ▼
XROS SDK (this document)
      │
      ├── xros-hal        — Hardware Abstraction Layer
      ├── xros-services   — System Services (Phase 2)
      ├── xros-runtime    — Application Runtime (Phase 3)
      └── xros-ai         — UNI AI Platform (Phase 4)
```

---

## 1. Platform Versioning (`xros/version.hpp`)

```cpp
#include "xros/version.hpp"

// Version constants
xros::version::XROS_VERSION_STRING   // "1.0.0"
xros::version::XROS_VERSION_MAJOR    // 1
xros::version::XROS_VERSION_MINOR    // 0
xros::version::XROS_VERSION_PATCH    // 0
xros::version::SDK_API_VERSION       // "1.0"
xros::version::AI_API_VERSION        // "1.0"
xros::version::XRAPP_FORMAT_VERSION  // 1

// Compile-time feature check
if (xros::version::atLeast(1, 0)) { ... }

// Human-readable banner
std::cout << xros::version::banner();
// → "Aquesa XROS 1.0.0 ("Aquesa") — HAL v1.0 | SDK v1.0 | AI v1.0"
```

---

## 2. Hardware Abstraction Layer (`xros-hal`)

All hardware access goes through `xros::hal::DeviceManager`.

### 2.1 DeviceManager

```cpp
#include "xros/hal/device_manager.hpp"

auto& dm = xros::hal::DeviceManager::get();
dm.initialize();

// Access individual services:
dm.getDisplayService();  // → IDisplayService*
dm.getCameraService();   // → ICameraService*
dm.getAudioService();    // → IAudioService*
dm.getSensorService();   // → ISensorService*
dm.getInputService();    // → IInputService*
dm.getPowerService();    // → IPowerService*
dm.getTimeService();     // → ITimeService*
dm.getStorageService();  // → IStorageService*
dm.getNetworkService();  // → INetworkService*
```

### 2.2 Display Service

```cpp
auto* disp = dm.getDisplayService();
int    w   = disp->width();          // e.g. 1920
int    h   = disp->height();         // e.g. 1080
float  fps = disp->refreshRate();    // e.g. 60.0f
void*  nwh = disp->getNativeWindowHandle();
```

### 2.3 Camera Service

```cpp
auto* cam = dm.getCameraService();
cam->open("/dev/video0");
cam->startCapture();

uint8_t* frame = cam->latestFrame();   // Raw YUYV frame data
int      fw    = cam->frameWidth();
int      fh    = cam->frameHeight();

cam->stopCapture();
cam->close();
```

### 2.4 Audio Service

```cpp
auto* audio = dm.getAudioService();

// Microphone capture
audio->startMicrophoneCapture();
audio->stopMicrophoneCapture();
bool active = audio->isMicrophoneActive();

// Real-time audio level (0.0–1.0)
float level = audio->getMicAudioLevel();

// Voice Activity Detection — polls for spoken text
std::string text;
if (audio->pollVoiceText(text)) {
    // User said something — text contains the spoken string
}

// Text-to-Speech
audio->speakText("Hello from XROS!");

// Diagnostic string
std::string info = audio->getAudioDiagnosticString();
```

### 2.5 Sensor / IMU Service

```cpp
auto* sensor = dm.getSensorService();

float ax = sensor->accelerometerX();  // m/s²
float ay = sensor->accelerometerY();
float az = sensor->accelerometerZ();

float qw = sensor->orientationW();    // Quaternion
float qx = sensor->orientationX();
float qy = sensor->orientationY();
float qz = sensor->orientationZ();
```

### 2.6 Power Service

```cpp
auto* power = dm.getPowerService();
int   pct   = power->batteryPercentage();   // 0–100
float temp  = power->cpuTemperatureCelsius(); // °C
bool  charging = power->isCharging();
```

### 2.7 Time Service

```cpp
auto* time = dm.getTimeService();
uint64_t ms = time->getMonotonicTimeMs();
```

### 2.8 Storage Service

```cpp
auto* storage = dm.getStorageService();
uint64_t total = storage->totalBytes();
uint64_t free  = storage->availableBytes();
```

### 2.9 Network Service

```cpp
auto* net = dm.getNetworkService();
bool  online = net->isConnected();
std::string ip = net->ipAddress();
```

---

## 3. System Services (`xros-services`)

### 3.1 ServiceManager

```cpp
#include "xros/services/service_manager.hpp"

auto& svcMgr = xros::services::ServiceManager::get();
svcMgr.registerService(myServicePtr);
svcMgr.startAllServices();
svcMgr.stopAllServices();
```

### 3.2 SettingsManager

```cpp
#include "xros/services/settings_manager.hpp"

auto& settings = xros::services::SettingsManager::get();
settings.setSetting("my.key", "value");
std::string val = settings.getSetting("my.key");
```

### 3.3 PermissionManager

```cpp
#include "xros/services/permission_manager.hpp"

auto& perms = xros::services::PermissionManager::get();
bool granted = perms.checkPermission("com.vendor.app", "CAMERA");
perms.grantPermission("com.vendor.app", "CAMERA");
perms.revokePermission("com.vendor.app", "CAMERA");
```

### 3.4 NotificationManager

```cpp
#include "xros/services/notification_manager.hpp"

auto& notif = xros::services::NotificationManager::get();
notif.pushNotification(
    "MyApp",            // sender
    "Title",            // title
    "Body message.",    // body
    xros::services::NotificationPriority::Normal
);
```

### 3.5 IdentityManager

```cpp
#include "xros/services/identity_manager.hpp"

auto& id = xros::services::IdentityManager::get();
std::string deviceId = id.getDeviceId();   // "AQUESA-XROS-xxxx"
```

### 3.6 SystemStateManager

```cpp
#include "xros/services/state_manager.hpp"

auto& state = xros::services::SystemStateManager::get();
state.setState(xros::services::SystemState::Active, "reason");
xros::services::SystemState s = state.currentState();
// States: Booting, Initializing, Active, Idle, Suspended, Shutdown
```

### 3.7 EventBus

```cpp
#include "xros/services/event_bus.hpp"

auto& bus = xros::services::EventBus::get();
bus.subscribe("AIStateChanged", [](const std::string& payload) {
    // handle event
});
bus.publish("MyEvent", "payload data");
```

### 3.8 UpdateManager (Phase 7)

```cpp
#include "xros/services/update_manager.hpp"

auto& updater = xros::services::UpdateManager::get();
updater.checkForUpdates([](xros::services::UpdateState state, const std::string& detail) {
    if (state == xros::services::UpdateState::Available) {
        updater.downloadUpdate();
    }
});
```

### 3.9 CrashReporter (Phase 7)

```cpp
#include "xros/services/crash_reporter.hpp"

auto& reporter = xros::services::CrashReporter::get();
reporter.initialize();
reporter.setTelemetryConsent(true);   // User must explicitly enable
reporter.processPendingReports();
size_t count = reporter.pendingReportCount();
reporter.deleteAllReports();          // User-triggered from Settings
```

---

## 4. Application Runtime (`xros-runtime`)

### 4.1 Application Model

All XROS apps extend `xros::sdk::IXROSApp`:

```cpp
#include "xros/sdk/xros_app.hpp"

class MyApp : public xros::sdk::IXROSApp {
public:
    std::string bundleId()  const override { return "com.vendor.myapp"; }
    std::string name()      const override { return "My App"; }
    std::string version()   const override { return "1.0.0"; }

    void onLaunch()  override { /* setup */ }
    void onUpdate(float dt) override { /* per-frame logic */ }
    void onSuspend() override { /* save state */ }
    void onResume()  override { /* restore state */ }
    void onQuit()    override { /* cleanup */ }
};
```

### 4.2 AppLifecycleManager

```cpp
#include "xros/runtime/app_lifecycle_manager.hpp"

auto& appRuntime = xros::runtime::AppLifecycleManager::get();
auto  myApp      = std::make_shared<MyApp>();

appRuntime.registerApp(myApp);
appRuntime.launchApp("com.vendor.myapp");
appRuntime.suspendApp("com.vendor.myapp");
appRuntime.resumeApp("com.vendor.myapp");
appRuntime.terminateApp("com.vendor.myapp");
appRuntime.updateAllApps(dt);
```

### 4.3 SpatialCompositor

```cpp
#include "xros/runtime/spatial_compositor.hpp"

auto& compositor = xros::runtime::SpatialCompositor::get();
compositor.initialize();
compositor.createWindow("com.vendor.myapp", 1.0f, 0.75f); // x, y spatial pos
compositor.destroyWindow("com.vendor.myapp");
```

---

## 5. UNI AI Platform (`xros-ai`)

### 5.1 AIService

```cpp
#include "xros/ai/ai_service.hpp"

xros::ai::AIRequest req;
req.requestId = "req_001";
req.input.hasText = true;
req.input.text = "What is my battery level?";
req.requiredCapabilities = { xros::ai::AICapability::LocalCommand };

xros::ai::AIService::get().ask(req, [](const xros::ai::AIResponse& resp) {
    std::cout << resp.responseText << "\n";
    // resp.executionLayer: Layer1_Local / Layer2_Edge / Layer3_Core
    // resp.latencyMs
    // resp.actions  → vector of ActionIntent
});
```

### 5.2 ActionEngine

```cpp
#include "xros/ai/action_engine.hpp"

xros::ai::ActionIntent intent;
intent.type       = xros::ai::ActionType::LaunchApp;
intent.targetId   = "com.aquesa.settings";

auto result = xros::ai::ActionEngine::get().execute(intent, "com.vendor.myapp");
if (result.success) {
    std::cout << result.resultData << "\n";
}
// ActionTypes: LaunchApp, CloseApp, QuerySystemResource, QueryHardwareStatus,
//              SetDisplayBrightness, PushNotification, SetSetting, SpeakText
```

### 5.3 Routing Layers

| Layer | Trigger Condition | Example Queries |
|---|---|---|
| **Layer 1 Local** | Always available, no network needed | Battery %, Time, Open app, System stats |
| **Layer 2 Edge** | Network available, low-latency needed | Medium reasoning, vision |
| **Layer 3 Core** | Full capability, cloud API | Complex reasoning, multimodal, planning |

---

## 6. Crash Handler (`xros/hal/crash_handler.hpp`)

```cpp
#include "xros/hal/crash_handler.hpp"

// Install once at process startup — before any other subsystem
xros::hal::CrashHandler::install("/var/log/xros/crash");

// Check if a crash occurred in a previous run
if (xros::hal::CrashHandler::hasCrashed()) {
    std::string logPath = xros::hal::CrashHandler::lastCrashLogPath();
}
```

Crash logs are written to `/var/log/xros/crash/crash_YYYYMMDD_HHMMSS_sigN.log` and converted to JSON by `CrashReporter`.

---

## 7. .xrapp Package Format

### manifest.json

```json
{
  "bundle_id":   "com.vendor.myapp",
  "name":        "My Spatial App",
  "version":     "1.0.0",
  "sdk_version": "1.0",
  "xros_min":    "1.0",
  "permissions": ["CAMERA", "AUDIO", "NETWORK"],
  "entry":       "bin/myapp"
}
```

### Package structure

```
MyApp.xrapp (tar.gz)
├── manifest.json
├── bin/
│   └── myapp            (ARM64 ELF)
├── ui/
│   ├── main.rml
│   └── main.rcss
├── assets/
│   └── icon.png
└── SIGNATURE            (Ed25519 base64, optional for dev)
```

### Building a package

```bash
# Create package
xrpkg create ./MyApp ./MyApp.xrapp

# Inspect package
xrpkg inspect ./MyApp.xrapp

# Install on device
sudo xrpkg install ./MyApp.xrapp

# List installed apps
xrpkg list

# Uninstall
sudo xrpkg uninstall com.vendor.myapp
```

---

## 8. Stress Testing

```bash
# Quick smoke test (60 seconds)
./scripts/stress_test.sh --quick

# 1 hour test
./scripts/stress_test.sh --duration 3600

# 24 hour test (production validation)
./scripts/stress_test.sh --duration 86400 --binary /opt/xros/shell/xros-shell

# 72 hour reliability test
./scripts/stress_test.sh --duration 259200 --log-dir /var/log/xros/stress
```

Results are written as structured JSON to the log directory.

---

## 9. XROS Platform Compatibility

| SDK API | Supported XROS Versions |
|---|---|
| SDK v1.0 | XROS 1.0.x |
| SDK v2.0 | XROS 2.0.x (future) |

Applications built against SDK v1.0 are guaranteed to run on any XROS 1.x release without recompilation.

---

*© Aquesa Inc. — Aquesa XROS SDK v1.0 API Reference*
