#include "xros/services/notification_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/hal/device_manager.hpp"
#include "xros/hal/logger.hpp"
#include <chrono>
#include <algorithm>

namespace xros {
namespace services {

NotificationManager& NotificationManager::get() {
    static NotificationManager instance;
    return instance;
}

bool NotificationManager::initialize() {
    hal::Logger::get().info("NotificationManager", "Notification system initialized.");
    return true;
}

bool NotificationManager::start() {
    return true;
}

void NotificationManager::stop() {
    clearAll();
}

uint64_t NotificationManager::pushNotification(const std::string& sender, const std::string& title, const std::string& message, NotificationPriority priority) {
    Notification n;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        n.id = m_nextId++;
        n.sender = sender;
        n.title = title;
        n.message = message;
        n.priority = priority;
        n.isDismissed = false;

        if (auto* time = hal::DeviceManager::get().getTimeService()) {
            n.timestampMs = time->getMonotonicTimeMs();
        } else {
            n.timestampMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        }

        m_notifications.push_back(n);
    }

    hal::Logger::get().info("NotificationManager", "New notification [" + sender + "]: " + title + " - " + message);
    EventBus::get().publish(EventType::NotificationPushed, sender, std::to_string(n.id) + ":" + title);
    return n.id;
}

bool NotificationManager::dismissNotification(uint64_t id) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& n : m_notifications) {
        if (n.id == id && !n.isDismissed) {
            n.isDismissed = true;
            return true;
        }
    }
    return false;
}

void NotificationManager::clearAll() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_notifications.clear();
}

std::vector<Notification> NotificationManager::getActiveNotifications() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<Notification> active;
    for (const auto& n : m_notifications) {
        if (!n.isDismissed) {
            active.push_back(n);
        }
    }
    return active;
}

std::vector<Notification> NotificationManager::getNotificationsByPriority(NotificationPriority minPriority) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<Notification> filtered;
    for (const auto& n : m_notifications) {
        if (!n.isDismissed && static_cast<int>(n.priority) >= static_cast<int>(minPriority)) {
            filtered.push_back(n);
        }
    }
    return filtered;
}

} // namespace services
} // namespace xros
