#include "core/logger.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>

namespace asg {

namespace {

std::mutex& log_mutex() {
    static std::mutex m;
    return m;
}

std::string to_lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

}  // namespace

LogLevel parse_log_level(std::string_view value) {
    const std::string lower = to_lower(value);
    if (lower == "error") return LogLevel::Error;
    if (lower == "warn" || lower == "warning") return LogLevel::Warn;
    if (lower == "debug") return LogLevel::Debug;
    if (lower == "trace") return LogLevel::Trace;
    return LogLevel::Info;
}

std::string_view log_level_name(LogLevel level) {
    switch (level) {
        case LogLevel::Error: return "error";
        case LogLevel::Warn:  return "warn";
        case LogLevel::Info:  return "info";
        case LogLevel::Debug: return "debug";
        case LogLevel::Trace: return "trace";
    }
    return "info";
}

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::set_level(LogLevel level) {
    std::lock_guard<std::mutex> lock(log_mutex());
    level_ = level;
}

LogLevel Logger::level() const {
    std::lock_guard<std::mutex> lock(log_mutex());
    return level_;
}

void Logger::log(LogLevel level, std::string_view component, std::string_view message) {
    std::lock_guard<std::mutex> lock(log_mutex());
    if (static_cast<int>(level) > static_cast<int>(level_)) {
        return;
    }

    const auto now = std::chrono::system_clock::now();
    const auto time_t_now = std::chrono::system_clock::to_time_t(now);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        now.time_since_epoch()) % 1000;

    std::tm tm_buf{};
    localtime_r(&time_t_now, &tm_buf);

    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S")
        << '.' << std::setw(3) << std::setfill('0') << ms.count()
        << " [" << log_level_name(level) << "]"
        << " [" << component << "] "
        << message << '\n';

    std::cerr << oss.str() << std::flush;
}

void log_error(std::string_view component, std::string_view message) {
    Logger::instance().log(LogLevel::Error, component, message);
}

void log_warn(std::string_view component, std::string_view message) {
    Logger::instance().log(LogLevel::Warn, component, message);
}

void log_info(std::string_view component, std::string_view message) {
    Logger::instance().log(LogLevel::Info, component, message);
}

void log_debug(std::string_view component, std::string_view message) {
    Logger::instance().log(LogLevel::Debug, component, message);
}

void log_trace(std::string_view component, std::string_view message) {
    Logger::instance().log(LogLevel::Trace, component, message);
}

}  // namespace asg
