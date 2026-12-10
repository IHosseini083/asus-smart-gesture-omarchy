# Contributing to ASUS Smart Gesture

Thank you for contributing! This project follows structured, spec-driven development using [Spec Kit](.specify/memory/constitution.md).

## Core Engineering Rules

Before opening a pull request, ensure your change upholds our constitution:

1. **Fail-safe passive input only**: Never introduce `EVIOCGRAB` or `uinput` requirements in the core daemon.
2. **Least privilege**: Everything runs unprivileged under `systemd --user`; never assume root execution.
3. **No hardcoded hardware assumptions**: Discover devices, axis bounds, backlights, and players dynamically.
4. **Core independence**: Keep `src/core/` free of Qt, Wayland, and Hyprland dependencies.
5. **Clean builds & tests**: Keep C++20 builds warning-free (`-Wall -Wextra -Wpedantic`), QML lint-clean, and all `ctest` suites passing.

## Development Workflow

1. Fork and branch from `main`.
2. Make focused, well-tested changes with clear imperative commit messages.
3. Run the local verification checks before submitting:
   ```bash
   /usr/lib/qt6/bin/qmllint --unqualified disable src/gui/qml/*.qml
   cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DASG_BUILD_TESTS=ON
   cmake --build build -j
   ctest --test-dir build --output-on-failure -V
   ```
4. Update relevant documentation (`docs/`, `README.md`, `CHANGELOG.md`) when behavior or configuration options change.
5. Open a pull request describing what changed, why, and how it was tested.

## Community Standards

All contributors are expected to uphold our [Code of Conduct](CODE_OF_CONDUCT.md).
