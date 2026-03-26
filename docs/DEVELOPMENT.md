# Development Setup

## Prerequisites

- macOS
- Xcode Command Line Tools (or full Xcode)
- CMake 3.24+
- Ninja

## Quick Start

Configure:

`cmake --preset debug`

Build:

`cmake --build --preset debug`

Run tests:

`ctest --preset debug`

Run the CLI scaffold:

`./build/debug/padsmith_cli`

## Build Presets

- `debug`: default local development
- `release`: optimized local build
- `asan`: address + undefined behavior sanitizer build

Examples:

`cmake --preset asan && cmake --build --preset asan && ctest --preset asan`

## Optional JUCE Wiring

JUCE integration is scaffolded but disabled by default.

To validate JUCE wiring, clone JUCE locally and configure with:

`cmake --preset debug -DPADSMITH_ENABLE_JUCE=ON -DJUCE_SOURCE_DIR=/absolute/path/to/JUCE`

If `PADSMITH_ENABLE_JUCE` is enabled without `JUCE_SOURCE_DIR`, configure will fail intentionally.

## Milestone 0 Guarantees

- Clean clone can configure/build/test.
- Baseline CI validates configure/build/test on macOS.
- Project has a stable path for upcoming JUCE app-shell integration.
