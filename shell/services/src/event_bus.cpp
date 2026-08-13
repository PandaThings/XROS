#include "xros/services/event_bus.hpp"
#include "xros/hal/time.hpp"
#include "xros/hal/device_manager.hpp"
#include "xros/hal/logger.hpp"
#include <chrono>

namespace xros {
namespace services {

EventBus& EventBus::get() {
    static EventBus instance;
    return instance;
}

uint64_t EventBus::subscribe(EventType type, EventCallback callback) {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint64_t subId = m_nextSubscriptionId++;
    m_subscriptions.push_back({subId, type, callback});
    return subId;
}

void EventBus::unsubscribe(uint64_t subscriptionId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto it = m_subscriptions.begin(); it != m_subscriptions.end(); ++it) {
        if (it->id == subscriptionId) {
            m_subscriptions.erase(it);
            break;
        }
    }
}

void EventBus::publish(const Event& event) {
    std::vector<EventCallback> matchedCallbacks;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (const auto& sub : m_subscriptions) {
            if (sub.type == event.type) {
                matchedCallbacks.push_back(sub.callback);
            }
        }
    }

    for (const auto& cb : matchedCallbacks) {
        try {
            cb(event);
        } catch (...) {
            hal::Logger::get().error("EventBus", "Exception caught during event callback dispatch!");
        }
    }
}

void EventBus::publish(EventType type, const std::string& source, const std::string& payload) {
    Event e;
    e.type = type;
    e.sourceComponent = source;
    e.payload = payload;
    
    if (auto* time = hal::DeviceManager::get().getTimeService()) {
        e.timestampMs = time->getMonotonicTimeMs();
    } else {
        e.timestampMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    publish(e);
}

} // namespace services
} // namespace xros
