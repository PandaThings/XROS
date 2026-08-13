#pragma once

#include <string>
#include <fstream>
#include <mutex>

namespace xros {
namespace hal {

enum class LogLevel {
    Debug,
    Info,
    Notice,
    Warning,
    Error,
    Critical
};

class Logger {
public:
    static Logger& get();

    void initialize(const std::string& logFilePath = "/tmp/xros.log", LogLevel minLevel = LogLevel::Info);
    void shutdown();

    void log(LogLevel level, const std::string& component, const std::string& message);

    void debug(const std::string& component, const std::string& message)    { log(LogLevel::Debug, component, message); }
    void info(const std::string& component, const std::string& message)     { log(LogLevel::Info, component, message); }
    void notice(const std::string& component, const std::string& message)   { log(LogLevel::Notice, component, message); }
    void warning(const std::string& component, const std::string& message)  { log(LogLevel::Warning, component, message); }
    void error(const std::string& component, const std::string& message)    { log(LogLevel::Error, component, message); }
    void critical(const std::string& component, const std::string& message) { log(LogLevel::Critical, component, message); }

    void setMinLevel(LogLevel level) { m_minLevel = level; }

private:
    Logger() = default;
    ~Logger();

    std::string levelToString(LogLevel level) const;

    std::mutex m_mutex;
    std::ofstream m_fileStream;
    LogLevel m_minLevel = LogLevel::Info;
    bool m_initialized = false;
};

} // namespace hal
} // namespace xros
