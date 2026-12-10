#pragma once

#include <optional>
#include <string>
#include <vector>

namespace asg {

class IHyprlandController {
public:
    virtual ~IHyprlandController() = default;
    virtual bool is_available() const = 0;
    virtual bool dispatch(const std::string& dispatcher, const std::string& args) = 0;
    virtual std::optional<std::string> active_window_class() = 0;
    virtual std::vector<std::string> open_window_classes() { return {}; }
    virtual int window_rounding() = 0;
};

class HyprlandController : public IHyprlandController {
public:
    bool is_available() const override;
    bool dispatch(const std::string& dispatcher, const std::string& args) override;
    std::optional<std::string> active_window_class() override;
    std::vector<std::string> open_window_classes() override;
    int window_rounding() override;

private:
    std::optional<std::string> socket_path() const;
    std::optional<std::string> send_command(const std::string& command) const;
};

}  // namespace asg
