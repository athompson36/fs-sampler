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

With JUCE enabled, run the GUI (macOS app bundle):

`open ./build/debug/padsmith_app_artefacts/Debug/PadSmith.app`

The app shows a **4×4 pad grid**, **New** / **Open…** / **Save** / **Save As…** (session JSON via `SessionWorkflow` + `SessionFileStore`, with autosave recovery on open), **Import audio…** (WAV/AIFF/FLAC/MP3 via JUCE), **Play** / **Stop** (preview selected pad; **double-click** a pad to play that pad; Stop is enabled only while audio is playing), **Undo** / **Redo**, and session stats. Import assigns the file to the **currently selected pad** using `SessionImportUseCase` plus `SessionWorkflow::assignFullSourceToPad`.

With focus in the main window (e.g. after clicking the pad grid), **keyboard shortcuts** (macOS **Cmd**): **N** new session, **O** open, **S** save, **Shift+S** save as, **Z** undo, **Shift+Z** or **Y** redo, **Escape** stop preview.

## Build Presets

- `debug`: default local development
- `release`: optimized local build
- `asan`: address + undefined behavior sanitizer build

Examples:

`cmake --preset asan && cmake --build --preset asan && ctest --preset asan`

## Optional JUCE Wiring

JUCE integration is scaffolded. On macOS, if JUCE exists at **`../SDKs/JUCE`** or **`../SDKs/Juice`** relative to this repo (sibling `SDKs` folder), or under **`/Applications/JUCE`** or **`/Applications/Juice`**, configure enables JUCE automatically and sets `JUCE_SOURCE_DIR` accordingly.

Configure **from this repository’s root** (`fs-sampler`), not from the JUCE SDK folder — `CMakePresets.json` lives here only.

Elsewhere, or for a non-standard path, configure with:

`cmake --preset debug -DPADSMITH_ENABLE_JUCE=ON -DJUCE_SOURCE_DIR=/absolute/path/to/JUCE`

If `PADSMITH_ENABLE_JUCE` is enabled without a valid `JUCE_SOURCE_DIR`, configure will fail intentionally.

## Milestone 0 Guarantees

- Clean clone can configure/build/test.
- Baseline CI validates configure/build/test on macOS.
- Project has a stable path for upcoming JUCE app-shell integration.
