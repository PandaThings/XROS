#pragma once

#include <string>
#include <vector>
#include <functional>
#include <mutex>
#include <memory>
#include <cstdint>

namespace xros {
namespace services {

enum class EventType {
    CameraStarted,
    CameraStopped,
    SensorUpdated,
    NetworkStateChanged,
    BatteryLow,
    ThermalWarning,
    ServiceStateChanged,
    NotificationPushed,
    SettingsChanged,
    AppStateChanged,
    UserAuthenticated,
    SystemStateChanged
};

struct Event {
    EventType type;
    std::string sourceComponent;
    std::string payload;
    uint64_t timestampMs = 0;
};

using EventCallback = std::function<void(const Event&)>;

class EventBus {
public:
    static EventBus& get();

    // Subscribe to a specific event type
    uint64_t subscribe(EventType type, EventCallback callback);

    // Unsubscribe by subscription ID
    void unsubscribe(uint64_t subscriptionId);

    // Publish an event synchronously to all subscribers
    void publish(const Event& event);

    // Publish a convenience event
    void publish(EventType type, const std::string& source, const std::string& payload);

private:
    EventBus() = default;
    ~EventBus() = default;

    struct Subscription {
        uint64_t id;
        EventType type;
        EventCallback callback;
    };

    std::mutex m_mutex;
    uint64_t m_nextSubscriptionId = 1;
    std::vector<Subscription> m_subscriptions;
};

} // namespace services
} // namespace xros
