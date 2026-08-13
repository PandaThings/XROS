#pragma once

#include "xros/services/service_base.hpp"
#include <string>
#include <map>
#include <mutex>

namespace xros {
namespace services {

class SettingsManager : public IService {
public:
    static SettingsManager& get();

    std::string getName() const override { return "SettingsManager"; }
    std::vector<std::string> getDependencies() const override { return {}; }

    bool initialize() override;
    bool start() override;
    void stop() override;
    ServiceHealth getHealthStatus() const override { return m_healthy ? ServiceHealth::Healthy : ServiceHealth::Failed; }
    std::string getStatusDetails() const override { return "Settings loaded: " + std::to_string(m_settings.size()); }

    // Key-value store API
    std::string getString(const std::string& key, const std::string& defaultValue = "") const;
    int getInt(const std::string& key, int defaultValue = 0) const;
    bool getBool(const std::string& key, bool defaultValue = false) const;

    void setString(const std::string& key, const std::string& value);
    void setInt(const std::string& key, int value);
    void setBool(const std::string& key, bool value);

    bool saveToFile(const std::string& filePath = "/tmp/xros_settings.json");
    bool loadFromFile(const std::string& filePath = "/tmp/xros_settings.json");

private:
    SettingsManager() = default;
    ~SettingsManager() = default;

    mutable std::mutex m_mutex;
    std::map<std::string, std::string> m_settings;
    bool m_healthy = false;
};

} // namespace services
} // namespace xros
