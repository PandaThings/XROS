#include "xros/services/identity_manager.hpp"
#include "xros/hal/logger.hpp"
#include <fstream>
#include <sstream>

namespace xros {
namespace services {

IdentityManager& IdentityManager::get() {
    static IdentityManager instance;
    return instance;
}

bool IdentityManager::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);

    // Read product UUID from sysfs if available on Linux, else generate synthetic identity
    std::ifstream f("/sys/class/dmi/id/product_uuid");
    if (f.is_open()) {
        f >> m_systemUuid;
    } else {
        m_systemUuid = "xros-dev-uuid-0000-1111-2222-3333";
    }

    m_deviceId = "AQUESA-XROS-" + m_systemUuid.substr(0, 8);
    hal::Logger::get().info("IdentityManager", "IdentityManager initialized. Device ID: " + m_deviceId);
    return true;
}

bool IdentityManager::start() { return true; }
void IdentityManager::stop() {}

std::string IdentityManager::getDeviceId() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_deviceId;
}

std::string IdentityManager::getSystemUuid() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_systemUuid;
}

} // namespace services
} // namespace xros
