#pragma once

#include <string>
#include <string_view>

namespace asg {

enum class LogLevel {
    Error = 0,
    Warn = 1,
    Info = 2,
    Debug = 3,
    Trace = 4,
};

LogLevel parse_log_level(std::string_view value);
std::string_view log_level_name(LogLevel level);

class Logger {
public:
    static Logger& instance();

    void set_level(LogLevel level);
    LogLevel level() const;

    void log(LogLevel level, std::string_view component, std::string_view message);

private:
    Logger() = default;
    LogLevel level_ = LogLevel::Info;
};

void log_error(std::string_view component, std::string_view message);
void log_warn(std::string_view component, std::string_view message);
void log_info(std::string_view component, std::string_view message);
void log_debug(std::string_view component, std::string_view message);
void log_trace(std::string_view component, std::string_view message);

}  // namespace asg
