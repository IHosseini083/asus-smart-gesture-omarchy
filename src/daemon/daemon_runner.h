#pragma once

#include "core/config.h"

#include <filesystem>
#include <string>

namespace asg {

struct DaemonOptions {
    std::filesystem::path config_path;
    bool dry_run_override = false;
    bool verbose_override = false;
};

int run_daemon(const DaemonOptions& options);

// Query or control a running daemon over its user-only runtime UNIX socket.
bool send_daemon_ipc_command(const std::string& json_command,
                             std::string* response_out = nullptr,
                             std::string* error_out = nullptr);

}  // namespace asg
