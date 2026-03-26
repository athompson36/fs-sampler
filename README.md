# Mono/Stereo Sampler for macOS — Cursor Starter

A Cursor-ready starter project for a standalone macOS sampling app focused on:

- Mono or stereo recording from selected audio interface inputs
- Drag-and-drop import of existing samples
- Drum one-shot extraction from vintage drum machines
- Melodic one-shot and loop chopping
- Manual trim/start/end editing
- 4x4 pad assignment workflow
- Export pipeline aimed at Native Instruments Maschine-compatible kit workflows

This starter is intentionally structured as a **product + architecture + implementation blueprint** rather than pretending to be a finished app. It gives Cursor the context, constraints, rules, and file layout needed to begin building with minimal ambiguity.

## Product name
Working title: **PadSmith**

Other optional names:
- Sample Forge
- Kit Miner
- Drum Archaeologist
- FS-Sampler

## Recommended stack

### Primary recommendation
- **JUCE** for audio engine, device I/O, waveform rendering helpers, file support, app shell
- **C++20** for the core engine
- **SwiftUI shell optional later** if a more native macOS front end is desired
- **Accelerate/vDSP** for fast analysis on macOS
- **JSON sidecars** for kit/session metadata in v1

### Why standalone first
A standalone app is the best v1 because it gives direct access to:
- hardware input routing
- multi-input interface selection
- low-latency monitoring
- background file processing
- batch chopping/classification
- export workflows outside plugin sandbox limitations

## Scope

### V1 goals
- Record mono or stereo audio from selected interface input(s)
- Import WAV/AIFF via drag and drop
- Display editable waveform
- Manual start/end trimming with fades
- Auto-detect hit transients
- Drum one-shot extraction mode
- Melodic chop mode
- 16-pad kit layout
- Export kit folder and Maschine-friendly asset structure

### V2 goals
- Improved drum classification and confidence scoring
- Root note and BPM detection
- Time-stretch / pitch workflows
- Choke groups, envelopes, pad colors, tags
- Template-based Maschine export research path

### V3 goals
- External MIDI learn
- Auto-sampling of external hardware instruments
- AU/VST companion plugin
- Expanded loop slicing and performance features

## Key constraints
- macOS first
- Focus on reliability over feature bloat
- Preserve original recordings non-destructively
- Keep DSP logic modular and testable
- Treat direct native Maschine file writing as a research track until validated

## Repository layout

- `docs/` product, architecture, and export notes
- `.cursor/rules/` implementation rules for Cursor
- `src/` source tree scaffold
- `tests/` unit/integration test notes and placeholders
- `scripts/` helper scripts

## Fast start in Cursor
1. Open this folder in Cursor.
2. Read `docs/PRD.md` and `docs/ARCHITECTURE.md` first.
3. Read `.cursor/rules/sampler-rules.mdc`.
4. Configure and build the milestone-0 scaffold:
   - `cmake --preset debug`
   - `cmake --build --preset debug`
   - `ctest --preset debug`
5. Then implement data models and audio engine interfaces.
6. Then build waveform import/record, then transient detection, then pad assignment.

## Suggested first implementation sequence
1. Session and sample models
2. Device/input selection engine
3. Audio recording pipeline
4. Waveform model + file import
5. Trim editor
6. Hit detection
7. Drum clustering/classification
8. 4x4 pad kit model
9. Export layer
10. UI polish

## Notes on Maschine export
This starter assumes two practical export tiers:

### Tier 1
Guaranteed useful:
- export normalized/sample-correct WAVs
- save kit metadata and pad mapping JSON
- folder structure designed for quick import into Maschine

### Tier 2
Research path:
- analyze Maschine-authored `.mxsnd` / `.mxgrp` files
- determine safe template-driven replacement strategy
- only implement after format assumptions are validated

See `docs/MASCHINE_EXPORT_NOTES.md`.
