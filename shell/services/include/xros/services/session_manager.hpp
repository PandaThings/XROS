#pragma once

#include <string>
#include <mutex>
#include <cstdint>

namespace xros {
namespace services {

struct UserProfile {
    std::string userId = "user";
    std::string displayName = "Default User";
    std::string role = "Owner";
    bool isAuthenticated = true;
};

class SessionManager {
public:
    static SessionManager& get();

    UserProfile getActiveUser() const;
    bool startSession(const std::string& userId, const std::string& displayName);
    void endSession();

    uint64_t getSessionDurationSeconds() const;

private:
    SessionManager();
    ~SessionManager() = default;

    mutable std::mutex m_mutex;
    UserProfile m_activeUser;
    uint64_t m_sessionStartTimeMs = 0;
};

} // namespace services
} // namespace xros
