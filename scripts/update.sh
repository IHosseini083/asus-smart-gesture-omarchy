#!/usr/bin/env bash
set -euo pipefail

# One-command updater for ASUS Smart Gesture (Omarchy / Arch Linux).
# Pulls latest changes from origin/main, rebuilds, runs tests, reinstalls,
# and restarts the background systemd --user service while preserving user config.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
INSTALL_ARGS=("--enable-service")

info()  { printf '\033[1;34m==>\033[0m %s\n' "$*"; }
ok()    { printf '\033[1;32m[OK]\033[0m %s\n' "$*"; }
error() { printf '\033[1;31m[ERROR]\033[0m %s\n' "$*" >&2; }

for arg in "$@"; do
    case "$arg" in
        --prefix=*|--no-udev|--no-service)
            INSTALL_ARGS+=("$arg")
            ;;
        -h|--help)
            cat <<EOF
Usage: $0 [options]
  --prefix=<dir>   Install prefix (passed to scripts/install.sh, default: /usr/local)
  --no-udev        Skip reinstalling /etc/udev/rules.d/70-asus-smart-gesture.rules
  --no-service     Do not enable or restart the systemd --user service
EOF
            exit 0
            ;;
        *)
            error "Unknown option: $arg"
            exit 1
            ;;
    esac
done

cd "$ROOT_DIR"

if ! command -v git >/dev/null 2>&1 || [[ ! -d .git ]]; then
    error "This directory is not a Git repository. Re-clone from https://github.com/IHosseini083/asus-smart-gesture-omarchy.git"
    exit 1
fi

if ! git diff --quiet || ! git diff --cached --quiet; then
    error "Uncommitted local changes detected. Commit or stash them before updating."
    exit 1
fi

OLD_VERSION="$(asus-smart-gesture version 2>/dev/null || echo 'not installed')"
info "Current version: ${OLD_VERSION}"

info "Fetching latest release from origin..."
git fetch --tags origin
git pull --ff-only origin main

info "Building, testing, and installing updated version..."
"${ROOT_DIR}/scripts/install.sh" "${INSTALL_ARGS[@]}"

if command -v systemctl >/dev/null 2>&1 && systemctl --user is-enabled asus-smart-gesture.service >/dev/null 2>&1; then
    info "Restarting background service..."
    systemctl --user daemon-reload
    systemctl --user restart asus-smart-gesture.service
fi

NEW_VERSION="$(asus-smart-gesture version 2>/dev/null || echo 'installed')"
echo
ok "Updated ASUS Smart Gesture: ${OLD_VERSION} -> ${NEW_VERSION}"
echo "  • Check status:    asus-smart-gesture status"
echo "  • Run diagnostics: asus-smart-gesture diagnose"
echo "  • Relaunch GUI/tray if currently open to load the updated interface."
