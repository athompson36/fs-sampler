# PadSmith Complete Development Roadmap

## Current State (Baseline)

The repository is currently a planning scaffold:
- Product and architecture documentation is present.
- Source tree exists with placeholder notes and a minimal `main.cpp`.
- No build system (`CMakeLists.txt`), no dependency manifest, and no CI pipeline are committed yet.
- No automated tests are implemented yet (only a test plan document).

This roadmap converts the scaffold into a production-ready standalone macOS app.

## Required Dependencies and Tooling

## 1) Core Build + Runtime Dependencies (Required)

- `C++20` toolchain (Apple Clang via modern Xcode)
- `JUCE` (audio I/O, app shell, GUI/audio utilities)
- macOS SDK with `CoreAudio`/`AudioToolbox` availability
- `Accelerate` / `vDSP` (analysis acceleration)
- `CMake` (recommended single source of truth for build orchestration)

## 2) Recommended Testing + Quality Dependencies (Required for sustainable dev)

- Unit test framework: `Catch2` **or** `GoogleTest` (pick one)
- Optional property/fuzz test support for DSP boundaries (later phase)
- `clang-format` (style consistency)
- `clang-tidy` (static analysis)
- Sanitizers in debug CI/local presets (`ASan`, `UBSan`)

## 3) Recommended Packaging/Automation Dependencies

- GitHub Actions (or equivalent) for build + test automation
- CMake presets for reproducible local/CI builds
- Export fixture assets for integration/regression test cases

## 4) Optional (V2+) Dependencies

- High-quality resampler/time-stretch library if required by V2 features
- Optional metadata library for future richer sample tags

## Versioning Guidance

Pin and document:
- JUCE major/minor version
- Minimum macOS target version
- Minimum Xcode + CMake versions
- Test framework version

Without pinning, reproducibility and onboarding will degrade quickly.

## Architecture Execution Order

Implement in this order to respect dependency direction:
1. Data models and persistence contracts
2. Audio device + recording engine
3. Import pipeline + waveform summaries
4. Editing engine (trim/fades/preview)
5. Analysis engine (onset/segmentation/features/clustering/classification)
6. Pad assignment strategies
7. Export engine
8. UI integration and workflow polish
9. Performance + reliability hardening

## Milestone Plan

## Milestone 0: Bootstrap and Infrastructure

**Goal:** Turn scaffold into a buildable/testable project foundation.

Deliverables:
- Add `CMakeLists.txt` and CMake presets (`debug`, `release`, `asan`).
- Vendor/integrate JUCE and verify basic app launch.
- Introduce `src/core` interfaces for module boundaries.
- Add initial test target and run one placeholder test in CI.
- Add `.gitignore` for build artifacts and generated exports.
- Create `docs/DEVELOPMENT.md` with exact local setup commands.

Exit criteria:
- Clean clone can build and run app shell.
- `ctest` (or equivalent) executes successfully.
- CI passes on baseline build + tests.

## Milestone 1: Foundation Domain Model + Audio Device Layer

**Goal:** Establish durable data model and input routing.

Deliverables:
- Implement `Session`, `SourceAudioFile`, `DerivedSample`, `Pad`, `Kit`.
- Implement `AudioDeviceService` with mono and stereo pair enumeration.
- Persist selected device/input routes into session metadata.
- Add unit tests for model serialization and pad invariants.

Exit criteria:
- User can enumerate/select input devices.
- Session save/load round-trips without data loss.

## Milestone 2: Recording and Import Pipeline

**Goal:** Get source material into the app reliably.

Deliverables:
- Implement `RecordingEngine` (mono/stereo capture, metering, buffering).
- Add drag-and-drop importer for WAV/AIFF/FLAC (convert unsupported to WAV).
- Build waveform overview cache generation.
- Add integration path: record/import -> visible waveform entry in session.

Exit criteria:
- User can record from selected input and see captured waveform.
- User can drop files and preview them immediately.

## Milestone 3: Editing Engine

**Goal:** Reliable sample shaping with non-destructive defaults.

Deliverables:
- Implement start/end markers with zoom/pan interaction contracts.
- Implement fade-in/fade-out and click-safe preview playback.
- Add non-destructive edit metadata + optional destructive render flow.
- Unit tests for boundary conditions (zero-length trims, end < start prevention).

Exit criteria:
- Edits are reversible and source files stay untouched.
- Preview playback reflects trim/fade settings accurately.

## Milestone 4: Drum One-Shot Mode

**Goal:** Auto-extract and map usable drum hits.

Deliverables:
- `OnsetDetector`, `Segmenter`, `FeatureExtractor`.
- Clustering and heuristic classifier for V1 drum classes.
- Candidate ranking and best-exemplar selection.
- Auto-map selected candidates onto 4x4 layout.
- Evaluation fixtures + regression tests over known recordings.

Exit criteria:
- Pipeline creates usable kits from drum-machine recordings.
- Classification quality meets baseline acceptance targets.

## Milestone 5: Melodic Chop Mode

**Goal:** Fast loop slicing and pad assignment workflows.

Deliverables:
- Slice modes: transient, silence, fixed-grid, manual markers.
- Assignment options: next-open-pad and replace-selected-pad.
- Root note/BPM placeholders persisted for V2 enhancement.
- Integration tests for full chop -> assign -> preview flow.

Exit criteria:
- User can create playable chopped melodic kits without manual file wrangling.

## Milestone 6: Export Engine (Maschine-Friendly Tier 1)

**Goal:** Deterministic portable export path.

Deliverables:
- Render edited pads to WAV with deterministic naming.
- Copy samples into kit folder structure.
- Serialize pad map/session metadata JSON.
- Add export determinism tests and portability checks.

Exit criteria:
- Export succeeds in under target runtime with repeatable identical output.

## Milestone 7: Reliability, UX Polish, and Release Candidate

**Goal:** Make v1 stable and practical for daily use.

Deliverables:
- Undo/redo stack for key edit operations.
- Autosave + crash recovery.
- Keyboard shortcuts and workflow shortcuts.
- Performance pass (large file handling, UI responsiveness).
- Error telemetry/logging strategy for supportability.

Exit criteria:
- MVP success criteria satisfied end-to-end.
- Release checklist passes.

## Cross-Cutting Engineering Tracks

## Test Strategy by Layer

- **Unit tests:** models, trim math, onset logic primitives, pad mapping, export naming.
- **Integration tests:** import/record -> edit -> assign -> export.
- **Golden fixtures:** fixed audio inputs with expected segment + export outputs.
- **Regression suite:** run on every merge in CI.

## Observability and Debuggability

- Structured logs around device state changes, recording sessions, analysis stages, export jobs.
- Timing metrics for DSP pipeline stages to catch performance regressions early.

## Performance Targets (Initial)

- Waveform interaction remains responsive on typical modern Macs.
- Analysis completes on practical sample lengths without UI stalls.
- Export throughput supports rapid iterative kit creation.

## Security and Data Safety

- Never mutate original source files.
- Explicit user consent for destructive operations.
- Write exports atomically (temp + rename) to avoid partial output corruption.

## Risks and Mitigations

- **Risk:** JUCE integration delays early progress.  
  **Mitigation:** Complete Milestone 0 first; block feature work until build/test loop is stable.

- **Risk:** Drum classification quality is inconsistent across source material.  
  **Mitigation:** Keep classifier behind interfaces; ship heuristic V1 with fixture-driven improvements.

- **Risk:** Maschine native format assumptions are incorrect.  
  **Mitigation:** Keep native writer as isolated research adapter; do not block Tier 1 export path.

- **Risk:** Performance regressions from analysis/UI coupling.  
  **Mitigation:** Run analysis off UI thread; add stage timing instrumentation from Milestone 4 onward.

## Definition of Done (Project-Level)

The project reaches v1 readiness when:
- User can record or import audio, edit samples, auto/manual assign to pads, and export deterministic kit outputs.
- Core paths are covered by automated unit + integration tests.
- Build/test pipeline is reproducible locally and in CI.
- Crash recovery and autosave protect active sessions.
- Documentation is sufficient for a new contributor to set up and deliver a feature in one day.

## Suggested First Sprint (2 Weeks)

1. Complete Milestone 0 bootstrap.
2. Complete Milestone 1 models + device enumeration.
3. Start Milestone 2 recording/import path with one integration test slice.

This gives a runnable vertical slice quickly while preserving architecture quality.
