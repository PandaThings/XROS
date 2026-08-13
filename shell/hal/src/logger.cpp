#include "xros/hal/logger.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <ctime>

namespace xros {
namespace hal {

Logger& Logger::get() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    shutdown();
}

void Logger::initialize(const std::string& logFilePath, LogLevel minLevel) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_minLevel = minLevel;

    if (!logFilePath.empty()) {
        m_fileStream.open(logFilePath, std::ios::out | std::ios::app);
    }
    m_initialized = true;
}

void Logger::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_fileStream.is_open()) {
        m_fileStream.close();
    }
    m_initialized = false;
}

std::string Logger::levelToString(LogLevel level) const {
    switch (level) {
        case LogLevel::Debug:    return "DEBUG";
        case LogLevel::Info:     return "INFO";
        case LogLevel::Notice:   return "NOTICE";
        case LogLevel::Warning:  return "WARN";
        case LogLevel::Error:    return "ERROR";
        case LogLevel::Critical: return "CRIT";
        default:                 return "UNKNOWN";
    }
}

void Logger::log(LogLevel level, const std::string& component, const std::string& message) {
    if (static_cast<int>(level) < static_cast<int>(m_minLevel)) {
        return;
    }

    std::lock_guard<std::mutex> lock(m_mutex);

    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);

    std::ostringstream ss;
    ss << "[" << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S") << "]"
       << " [" << levelToString(level) << "]"
       << " [" << component << "] "
       << message;

    std::string formattedStr = ss.str();

    // Print to terminal/stderr
    if (level == LogLevel::Error || level == LogLevel::Critical) {
        std::cerr << formattedStr << "\n";
    } else {
        std::cout << formattedStr << "\n";
    }

    // Write to file log if initialized
    if (m_fileStream.is_open()) {
        m_fileStream << formattedStr << "\n";
        m_fileStream.flush();
    }
}

} // namespace hal
} // namespace xros
