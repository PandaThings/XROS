#include "xros/services/settings_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/hal/logger.hpp"
#include <fstream>
#include <sstream>

namespace xros {
namespace services {

SettingsManager& SettingsManager::get() {
    static SettingsManager instance;
    return instance;
}

bool SettingsManager::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);
    // Set default system settings
    m_settings["system.name"]       = "Aquesa XROS";
    m_settings["system.version"]    = "0.3.0";
    m_settings["display.resolution"] = "1920x1080";
    m_settings["camera.device"]     = "/dev/video0";
    m_settings["camera.enabled"]    = "true";
    m_settings["audio.volume"]      = "80";
    m_settings["xr.mode"]           = "simulation";
    m_settings["ui.hud_position"]   = "top-left";
    m_healthy = true;

    // Load override settings if available
    loadFromFile("/tmp/xros_settings.json");
    hal::Logger::get().info("SettingsManager", "Settings initialized (" + std::to_string(m_settings.size()) + " keys).");
    return true;
}

bool SettingsManager::start() {
    m_healthy = true;
    return true;
}

void SettingsManager::stop() {
    saveToFile("/tmp/xros_settings.json");
}

std::string SettingsManager::getString(const std::string& key, const std::string& defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_settings.find(key);
    return (it != m_settings.end()) ? it->second : defaultValue;
}

int SettingsManager::getInt(const std::string& key, int defaultValue) const {
    std::string s = getString(key, "");
    if (s.empty()) return defaultValue;
    try { return std::stoi(s); } catch (...) { return defaultValue; }
}

bool SettingsManager::getBool(const std::string& key, bool defaultValue) const {
    std::string s = getString(key, "");
    if (s.empty()) return defaultValue;
    return s == "true" || s == "1" || s == "yes";
}

void SettingsManager::setString(const std::string& key, const std::string& value) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_settings[key] = value;
    }
    EventBus::get().publish(EventType::SettingsChanged, "SettingsManager", key + "=" + value);
}

void SettingsManager::setInt(const std::string& key, int value) {
    setString(key, std::to_string(value));
}

void SettingsManager::setBool(const std::string& key, bool value) {
    setString(key, value ? "true" : "false");
}

bool SettingsManager::saveToFile(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::ofstream f(filePath);
    if (!f.is_open()) return false;

    f << "{\n";
    size_t count = 0;
    for (const auto& [k, v] : m_settings) {
        f << "  \"" << k << "\": \"" << v << "\"" << (++count < m_settings.size() ? "," : "") << "\n";
    }
    f << "}\n";
    return true;
}

bool SettingsManager::loadFromFile(const std::string& filePath) {
    std::ifstream f(filePath);
    if (!f.is_open()) return false;

    std::string line;
    while (std::getline(f, line)) {
        auto colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            auto keyStart = line.find('"');
            auto keyEnd   = line.find('"', keyStart + 1);
            auto valStart = line.find('"', colonPos);
            auto valEnd   = line.find('"', valStart + 1);

            if (keyStart != std::string::npos && keyEnd != std::string::npos &&
                valStart != std::string::npos && valEnd != std::string::npos) {
                std::string k = line.substr(keyStart + 1, keyEnd - keyStart - 1);
                std::string v = line.substr(valStart + 1, valEnd - valStart - 1);
                m_settings[k] = v;
            }
        }
    }
    return true;
}

} // namespace services
} // namespace xros
