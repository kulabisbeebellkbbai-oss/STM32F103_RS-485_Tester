# Repository Guidelines

## Project Structure & Module Organization

Keep source code in `src/`, tests in `tests/`, assets in `assets/`, and contributor notes in `docs/` as the project grows. Keep `.agents/` and `.codex/` for local agent metadata.

## Build, Test, and Development Commands

- `pio test -e native` runs host-side Unity tests for protocol parsing and validation.
- `make native-usb-f103c6` builds the native USB CDC STM32F103C6 firmware.
- `make flash-native-usb-f103c6` flashes the native USB CDC STM32F103C6 firmware with `st-flash`.
- `pio run -e bluepill_f103c6` builds the default STM32F103C6 Blue Pill firmware.
- `pio run -e bluepill_f103c6 -t upload` flashes the default firmware with ST-LINK.
- `pio run -e bluepill_f103c8` builds the larger STM32F103C8 Blue Pill variant.
- `pio device monitor -b 115200` opens the USB command interface.

## Coding Style & Naming Conventions

Follow the conventions of the language and framework used in this project. Prefer descriptive module names and small, focused files.

## Testing Guidelines

Add tests with new behavior and mirror the source layout where practical. Name tests after the behavior they verify.

## Commit & Pull Request Guidelines

Use clear imperative commit messages. Pull requests should include a short summary, test results, and relevant screenshots for UI changes.
