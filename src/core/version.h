#pragma once

#include <string_view>

namespace asg {

inline constexpr std::string_view kAppName = "asus-smart-gesture";
inline constexpr std::string_view kAppDisplayName = "ASUS Smart Gesture";
inline constexpr std::string_view kAppVersion = "0.2.0";
inline constexpr std::string_view kRepoUrl = "https://github.com/IHosseini083/asus-smart-gesture-omarchy";
inline constexpr std::string_view kReleasesUrl = "https://github.com/IHosseini083/asus-smart-gesture-omarchy/releases";
inline constexpr std::string_view kLatestReleaseApiUrl =
    "https://api.github.com/repos/IHosseini083/asus-smart-gesture-omarchy/releases/latest";
inline constexpr int kConfigSchemaVersion = 1;

}  // namespace asg
