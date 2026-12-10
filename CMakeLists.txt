cmake_minimum_required(VERSION 3.22)

project(asus-smart-gesture
    VERSION 0.3.0
    DESCRIPTION "Native Linux touchpad edge gesture utility for Omarchy and Hyprland"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ASG_BUILD_TESTS "Build automated test suite" ON)
option(ASG_BUILD_GUI "Build Qt6/QML graphical settings and tray app" ON)
option(ASG_BUILD_DAEMON "Build daemon and CLI binary" ON)

include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBEVDEV REQUIRED IMPORTED_TARGET libevdev)
pkg_check_modules(LIBUDEV REQUIRED IMPORTED_TARGET libudev)
pkg_check_modules(TOMLPLUSPLUS REQUIRED IMPORTED_TARGET tomlplusplus)

# Strict warning flags for our own targets
add_library(asg_warnings INTERFACE)
target_compile_options(asg_warnings INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Wno-sign-conversion
)

# ---------------------------------------------------------------------------
# Pure C++20 Core Library (zero Qt / Wayland / desktop dependency)
# ---------------------------------------------------------------------------
add_library(edgegesture_core STATIC
    src/core/logger.cpp
    src/core/config.cpp
    src/core/device_discovery.cpp
    src/core/evdev_reader.cpp
    src/core/gesture_engine.cpp
)

target_include_directories(edgegesture_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(edgegesture_core
    PUBLIC
        PkgConfig::LIBEVDEV
        PkgConfig::LIBUDEV
        PkgConfig::TOMLPLUSPLUS
    PRIVATE
        asg_warnings
)

# ---------------------------------------------------------------------------
# Daemon, Actions, OSD & CLI (enabled when source files are present)
# ---------------------------------------------------------------------------
if(ASG_BUILD_DAEMON AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cli/main.cpp")
    find_package(Qt6 REQUIRED COMPONENTS Core DBus)
    set(CMAKE_AUTOMOC ON)

    add_library(edgegesture_runtime STATIC
        src/actions/audio_controller.cpp
        src/actions/brightness_controller.cpp
        src/actions/media_controller.cpp
        src/actions/hyprland_controller.cpp
        src/actions/action_dispatcher.cpp
        src/osd/omarchy_osd.cpp
        src/osd/osd_backend.cpp
        src/daemon/daemon_runner.cpp
        src/cli/cli.cpp
    )

    target_include_directories(edgegesture_runtime PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(edgegesture_runtime
        PUBLIC
            edgegesture_core
            Qt6::Core
            Qt6::DBus
        PRIVATE
            asg_warnings
    )

    add_executable(asus-smart-gesture
        src/cli/main.cpp
    )

    target_link_libraries(asus-smart-gesture
        PRIVATE
            edgegesture_runtime
            asg_warnings
    )

    install(TARGETS asus-smart-gesture
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

# ---------------------------------------------------------------------------
# Native Wayland Qt6/QML GUI, System Tray & LayerShellQt OSD
# ---------------------------------------------------------------------------
if(ASG_BUILD_GUI AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/gui/gui_main.cpp")
    find_package(Qt6 REQUIRED COMPONENTS Core DBus Gui Network Quick QuickControls2 Svg WaylandClient)
    find_package(LayerShellQt REQUIRED)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    add_library(edgegesture_gui_lib STATIC
        src/gui/theme.cpp
        src/gui/settings_backend.cpp
        src/osd/wayland_osd.cpp
        src/tray/status_notifier.cpp
        src/gui/resources.qrc
    )

    target_include_directories(edgegesture_gui_lib PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(edgegesture_gui_lib
        PUBLIC
            edgegesture_core
            edgegesture_runtime
            Qt6::Core
            Qt6::DBus
            Qt6::Gui
            Qt6::Network
            Qt6::Quick
            Qt6::QuickControls2
            Qt6::Svg
            Qt6::WaylandClient
            LayerShellQt::Interface
        PRIVATE
            asg_warnings
    )

    add_executable(asus-smart-gesture-gui
        src/gui/gui_main.cpp
    )

    target_link_libraries(asus-smart-gesture-gui
        PRIVATE
            edgegesture_gui_lib
            asg_warnings
    )

    install(TARGETS asus-smart-gesture-gui
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

# ---------------------------------------------------------------------------
# Install desktop, icon, systemd user service, udev rule, and example config
# ---------------------------------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/desktop/asus-smart-gesture.desktop")
    install(FILES packaging/desktop/asus-smart-gesture.desktop
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/desktop/asus-smart-gesture.svg")
    install(FILES packaging/desktop/asus-smart-gesture.svg
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/systemd/asus-smart-gesture.service")
    install(FILES packaging/systemd/asus-smart-gesture.service
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/systemd/user
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/config.example.toml")
    install(FILES config/config.example.toml
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/asus-smart-gesture
    )
endif()

# ---------------------------------------------------------------------------
# Automated Test Suite
# ---------------------------------------------------------------------------
if(ASG_BUILD_TESTS)
    enable_testing()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gesture_engine.cpp")
        add_executable(test_gesture_engine tests/test_gesture_engine.cpp)
        target_link_libraries(test_gesture_engine PRIVATE edgegesture_core asg_warnings)
        add_test(NAME core.gesture_engine COMMAND test_gesture_engine)
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_config.cpp")
        add_executable(test_config tests/test_config.cpp)
        target_link_libraries(test_config PRIVATE edgegesture_core asg_warnings)
        add_test(NAME core.config COMMAND test_config)
    endif()

    if(TARGET edgegesture_runtime AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_action_dispatcher.cpp")
        add_executable(test_action_dispatcher tests/test_action_dispatcher.cpp)
        target_link_libraries(test_action_dispatcher PRIVATE edgegesture_runtime asg_warnings)
        add_test(NAME runtime.action_dispatcher COMMAND test_action_dispatcher)
    endif()

    if(TARGET asus-smart-gesture AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.cpp")
        add_executable(test_cli tests/test_cli.cpp)
        target_link_libraries(test_cli PRIVATE edgegesture_runtime asg_warnings)
        target_compile_definitions(test_cli PRIVATE ASG_CLI_BINARY="$<TARGET_FILE:asus-smart-gesture>")
        add_test(NAME runtime.cli COMMAND test_cli)
    endif()

    if(TARGET edgegesture_gui_lib AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gui.cpp")
        find_package(Qt6 REQUIRED COMPONENTS Test)
        add_executable(test_gui tests/test_gui.cpp)
        target_link_libraries(test_gui PRIVATE edgegesture_gui_lib Qt6::Test asg_warnings)
        add_test(NAME gui.window_and_backend COMMAND test_gui)
        set_tests_properties(gui.window_and_backend PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1"
        )
    endif()
endif()
