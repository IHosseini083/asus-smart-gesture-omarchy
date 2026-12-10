# Security Policy

## Security Architecture

Input handling is treated as a security-critical subsystem in `asus-smart-gesture`:

1. **Seat-Scoped Touchpad Access Only**: The shipped udev rule (`60-asus-smart-gesture.rules`) applies `TAG+="uaccess"` **strictly** to `ENV{ID_INPUT_TOUCHPAD}=="1"`. Keyboards, mice, and other input devices are never exposed to the user or the daemon.
2. **Zero Input Grabbing or Injection**: The daemon opens touchpad event nodes with `O_RDONLY | O_NONBLOCK | O_CLOEXEC`. It never calls `EVIOCGRAB` and never opens `/dev/uinput`.
3. **Unprivileged User Execution**: The daemon runs as a hardened `systemd --user` service (`NoNewPrivileges=yes`, `ProtectSystem=strict`, `PrivateTmp=yes`, `RestrictAddressFamilies=AF_UNIX`, `LockPersonality=yes`, `RestrictNamespaces=yes`, `RestrictSUIDSGID=yes`).
4. **Private Runtime IPC**: The daemon telemetry/control UNIX socket (`$XDG_RUNTIME_DIR/asus-smart-gesture.sock`) is created with mode `0600` (accessible solely by the owning user).
5. **Explicit Custom Commands**: Custom `cmd:` actions only run commands explicitly written by the user in their own `~/.config/asus-smart-gesture/config.toml`.

## Supported Versions

| Version | Supported |
|---------|-----------|
| `0.1.x` | Yes |

## Reporting a Vulnerability

If you discover a security issue (such as overly broad udev rules, IPC privilege exposure, or command injection):

- **Do not** open a public issue with exploit details.
- Report privately via GitHub Security Advisories or email the maintainer (`IHosseini083@gmail.com`).
- Include affected version, reproduction steps, and potential impact. We aim to acknowledge reports within 72 hours.
