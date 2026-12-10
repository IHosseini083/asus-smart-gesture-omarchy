#!/usr/bin/env bash
set -euo pipefail

# One-command installer for ASUS Smart Gesture (Omarchy / Arch Linux).
# Builds cleanly from source, installs binaries, desktop launcher, icon,
# hardened systemd --user service, and seat-scoped touchpad udev rule.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
PREFIX="${PREFIX:-/usr/local}"
ENABLE_SERVICE="${ENABLE_SERVICE:-ask}"
INSTALL_UDEV="${INSTALL_UDEV:-yes}"

info()  { printf '\033[1;34m==>\033[0m %s\n' "$*"; }
ok()    { printf '\033[1;32m[OK]\033[0m %s\n' "$*"; }
warn()  { printf '\033[1;33m[WARN]\033[0m %s\n' "$*"; }
error() { printf '\033[1;31m[ERROR]\033[0m %s\n' "$*" >&2; }

for arg in "$@"; do
    case "$arg" in
        --prefix=*) PREFIX="${arg#*=}" ;;
        --enable-service) ENABLE_SERVICE="yes" ;;
        --no-service) ENABLE_SERVICE="no" ;;
        --no-udev) INSTALL_UDEV="no" ;;
        -h|--help)
            cat <<EOF
Usage: $0 [options]
  --prefix=<dir>      Install prefix (default: /usr/local; use ~/.local for user-only install)
  --enable-service    Automatically enable and start systemd --user service
  --no-service        Do not enable systemd --user service
  --no-udev           Skip installing /etc/udev/rules.d/70-asus-smart-gesture.rules
EOF
            exit 0
            ;;
        *)
            error "Unknown option: $arg"
            exit 1
            ;;
    esac
done

info "Checking build & runtime dependencies..."
missing_cmds=()
for cmd in cmake g++ pkg-config; do
    command -v "$cmd" >/dev/null 2>&1 || missing_cmds+=("$cmd")
done
if (( ${#missing_cmds[@]} > 0 )); then
    error "Missing required build tools: ${missing_cmds[*]}"
    echo "Install them on Arch/Omarchy with:"
    echo "  sudo pacman -S --needed base-devel cmake pkgconf libevdev tomlplusplus qt6-base qt6-declarative qt6-wayland qt6-svg layer-shell-qt wireplumber"
    exit 1
fi

for pc in libevdev libudev tomlplusplus Qt6Core Qt6DBus Qt6Network Qt6Quick Qt6WaylandClient; do
    if ! pkg-config --exists "$pc" 2>/dev/null; then
        error "Missing development library via pkg-config: $pc"
        echo "Install required packages on Arch/Omarchy:"
        echo "  sudo pacman -S --needed libevdev systemd-libs tomlplusplus qt6-base qt6-declarative qt6-wayland qt6-svg layer-shell-qt wireplumber"
        exit 1
    fi
done
ok "All build dependencies found."

info "Building ASUS Smart Gesture..."
cmake -B "$BUILD_DIR" -S "$ROOT_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DASG_BUILD_TESTS=ON
cmake --build "$BUILD_DIR" -j"$(nproc)"

info "Running automated verification suite..."
ctest --test-dir "$BUILD_DIR" --output-on-failure
ok "All tests passed."

SUDO=""
if [[ ! -w "$PREFIX" && "$EUID" -ne 0 ]]; then
    SUDO="sudo"
fi

info "Installing files to ${PREFIX}..."
$SUDO cmake --install "$BUILD_DIR"

# Install user systemd unit pointing to chosen prefix binary
USER_UNIT_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user"
mkdir -p "$USER_UNIT_DIR"
sed "s|/usr/bin/asus-smart-gesture|${PREFIX}/bin/asus-smart-gesture|g" \
    "${ROOT_DIR}/packaging/systemd/asus-smart-gesture.service" \
    > "${USER_UNIT_DIR}/asus-smart-gesture.service"
ok "Installed systemd user unit to ${USER_UNIT_DIR}/asus-smart-gesture.service"

if [[ "$INSTALL_UDEV" == "yes" ]]; then
    info "Installing seat-scoped touchpad udev rule (read-only access to touchpads only)..."
    # Remove any legacy 60-asus-smart-gesture.rules from earlier installs
    if [[ -f /etc/udev/rules.d/60-asus-smart-gesture.rules ]]; then
        sudo rm -f /etc/udev/rules.d/60-asus-smart-gesture.rules
    fi
    sudo install -Dm644 "${ROOT_DIR}/packaging/udev/70-asus-smart-gesture.rules" \
        /etc/udev/rules.d/70-asus-smart-gesture.rules
    sudo udevadm control --reload-rules
    sudo udevadm trigger --subsystem-match=input --action=change
    sudo udevadm settle --timeout=3 2>/dev/null || true
    ok "Touchpad uaccess rule applied immediately (no re-login required)."
fi

# Initialize default config if not already present
"${PREFIX}/bin/asus-smart-gesture" config init

info "Running hardware & permission diagnostics..."
"${PREFIX}/bin/asus-smart-gesture" diagnose || true

if [[ "$ENABLE_SERVICE" == "ask" && -t 0 ]]; then
    read -r -p "Enable and start the background gesture service now? [Y/n] " reply
    reply="${reply:-Y}"
    if [[ "$reply" =~ ^[Yy]$ ]]; then
        ENABLE_SERVICE="yes"
    else
        ENABLE_SERVICE="no"
    fi
fi

if [[ "$ENABLE_SERVICE" == "yes" ]]; then
    systemctl --user daemon-reload
    systemctl --user enable --now asus-smart-gesture.service
    ok "Background service enabled and started."
fi

echo
ok "Installation complete!"
echo "  • Open GUI settings:  asus-smart-gesture-gui  (or search 'ASUS Smart Gesture' in launcher)"
echo "  • Check status:       asus-smart-gesture status"
echo "  • Uninstall cleanly:  ${ROOT_DIR}/scripts/uninstall.sh"
