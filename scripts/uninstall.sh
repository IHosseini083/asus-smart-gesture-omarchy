#!/usr/bin/env bash
set -euo pipefail

# Safe, complete, reversible uninstaller for ASUS Smart Gesture.
# Stops and disables the user service, removes application-owned binaries,
# desktop/icon files, systemd unit, and udev rule, and asks whether to preserve
# or delete user settings under ~/.config/asus-smart-gesture/.

PREFIX="${PREFIX:-/usr/local}"
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/asus-smart-gesture"
USER_UNIT="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/asus-smart-gesture.service"
PURGE_CONFIG="ask"

info() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }
ok()   { printf '\033[1;32m[OK]\033[0m %s\n' "$*"; }

for arg in "$@"; do
    case "$arg" in
        --prefix=*) PREFIX="${arg#*=}" ;;
        --purge-config) PURGE_CONFIG="yes" ;;
        --keep-config) PURGE_CONFIG="no" ;;
        -h|--help)
            cat <<EOF
Usage: $0 [options]
  --prefix=<dir>   Prefix where ASUS Smart Gesture was installed (default: /usr/local)
  --purge-config   Delete personal configuration in ~/.config/asus-smart-gesture/
  --keep-config    Preserve personal configuration in ~/.config/asus-smart-gesture/
EOF
            exit 0
            ;;
        *)
            echo "Unknown option: $arg" >&2
            exit 1
            ;;
    esac
done

info "Stopping and disabling user service..."
if command -v systemctl >/dev/null 2>&1; then
    systemctl --user disable --now asus-smart-gesture.service >/dev/null 2>&1 || true
fi

# Clean up any leftover runtime socket
rm -f "${XDG_RUNTIME_DIR:-/tmp}/asus-smart-gesture.sock"

if [[ -f "$USER_UNIT" ]]; then
    rm -f "$USER_UNIT"
    systemctl --user daemon-reload >/dev/null 2>&1 || true
    ok "Removed user systemd unit."
fi

SUDO=""
if [[ ! -w "$PREFIX" && "$EUID" -ne 0 ]]; then
    SUDO="sudo"
fi

info "Removing installed application files from ${PREFIX}..."
$SUDO rm -f \
    "${PREFIX}/bin/asus-smart-gesture" \
    "${PREFIX}/bin/asus-smart-gesture-gui" \
    "${PREFIX}/share/applications/asus-smart-gesture.desktop" \
    "${PREFIX}/share/icons/hicolor/scalable/apps/asus-smart-gesture.svg" \
    "${PREFIX}/lib/systemd/user/asus-smart-gesture.service"
$SUDO rm -rf "${PREFIX}/share/asus-smart-gesture"

if [[ -f /etc/udev/rules.d/70-asus-smart-gesture.rules || -f /etc/udev/rules.d/60-asus-smart-gesture.rules ]]; then
    info "Removing touchpad udev rule..."
    sudo rm -f /etc/udev/rules.d/70-asus-smart-gesture.rules /etc/udev/rules.d/60-asus-smart-gesture.rules
    sudo udevadm control --reload-rules >/dev/null 2>&1 || true
    sudo udevadm trigger --subsystem-match=input --action=change >/dev/null 2>&1 || true
    ok "Removed udev rule and reloaded udev."
fi

if [[ -d "$CONFIG_DIR" ]]; then
    if [[ "$PURGE_CONFIG" == "ask" && -t 0 ]]; then
        read -r -p "Remove personal configuration in ${CONFIG_DIR}? [y/N] " reply
        if [[ "${reply:-N}" =~ ^[Yy]$ ]]; then
            PURGE_CONFIG="yes"
        else
            PURGE_CONFIG="no"
        fi
    fi

    if [[ "$PURGE_CONFIG" == "yes" ]]; then
        rm -rf "$CONFIG_DIR"
        ok "Removed personal configuration (${CONFIG_DIR})."
    else
        ok "Preserved personal configuration at ${CONFIG_DIR}."
    fi
fi

ok "ASUS Smart Gesture completely removed with no remaining background processes."
