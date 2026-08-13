#pragma once

#include "xros/services/service_base.hpp"
#include <string>
#include <vector>
#include <mutex>
#include <cstdint>

namespace xros {
namespace services {

enum class NotificationPriority {
    Low,
    Normal,
    High,
    Critical
};

struct Notification {
    uint64_t id = 0;
    std::string sender;
    std::string title;
    std::string message;
    NotificationPriority priority = NotificationPriority::Normal;
    uint64_t timestampMs = 0;
    bool isDismissed = false;
};

class NotificationManager : public IService {
public:
    static NotificationManager& get();

    std::string getName() const override { return "NotificationManager"; }
    std::vector<std::string> getDependencies() const override { return {}; }

    bool initialize() override;
    bool start() override;
    void stop() override;
    ServiceHealth getHealthStatus() const override { return ServiceHealth::Healthy; }
    std::string getStatusDetails() const override { return "Active notifications: " + std::to_string(getActiveNotifications().size()); }

    // Notification API
    uint64_t pushNotification(const std::string& sender, const std::string& title, const std::string& message, NotificationPriority priority = NotificationPriority::Normal);
    bool dismissNotification(uint64_t id);
    void clearAll();

    std::vector<Notification> getActiveNotifications() const;
    std::vector<Notification> getNotificationsByPriority(NotificationPriority minPriority) const;

private:
    NotificationManager() = default;
    ~NotificationManager() = default;

    mutable std::mutex m_mutex;
    uint64_t m_nextId = 1;
    std::vector<Notification> m_notifications;
};

} // namespace services
} // namespace xros
