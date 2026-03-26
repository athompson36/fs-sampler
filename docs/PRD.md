# Product Requirements Document

## Product
Standalone macOS mono/stereo sampling application for recording, chopping, assigning, editing, and exporting sample kits.

## Vision
Create a focused, modern sampling app that makes it easy to capture sounds from hardware, auto-extract useful one-shots, chop melodic material, assign results to a 4x4 pad grid, and prepare kits for Native Instruments Maschine-centered workflows.

## Target users
- beatmakers using external hardware drum machines and synths
- users sampling vintage devices with inconsistent timing and level
- Maschine users who want faster capture/chop/export workflows
- sample pack creators and personal kit builders

## User stories

### Recording
- As a user, I want to choose a specific mono input or stereo input pair from my audio interface.
- As a user, I want to record directly into the app with input metering.
- As a user, I want threshold-triggered recording for capturing isolated hits.

### Importing
- As a user, I want to drag and drop pre-recorded audio files into the app.
- As a user, I want imported files to appear immediately in the waveform editor.

### Drum one-shot extraction
- As a user, I want to record a pattern from my drum machine and have the app identify different drum sound types.
- As a user, I want the app to automatically choose the cleanest example of each sound.
- As a user, I want those sounds mapped logically to a modern 4x4 drum pad layout.

### Melodic slicing
- As a user, I want to slice melodic loops by transient, silence, or grid.
- As a user, I want to assign slices to open pads or replace the contents of a selected pad.

### Editing
- As a user, I want to manually adjust sample start and end points.
- As a user, I want fades to prevent clicks.
- As a user, I want per-pad playback previews.

### Exporting
- As a user, I want to export a completed kit in a structure that is easy to use with Maschine.
- As a user, I want all samples copied into the export so the kit is portable.

## Functional requirements

### FR-1 Audio input selection
- enumerate available CoreAudio/JUCE devices
- show available mono inputs and stereo pairs
- allow live selection and persistence

### FR-2 Recording
- mono and stereo recording
- user-defined sample rate where feasible
- waveform capture and temp-file buffering
- optional auto-trim leading/trailing silence

### FR-3 Sample import
- accept drag-and-drop WAV/AIFF/FLAC if supported
- convert unsupported internal formats to project-standard WAV if needed

### FR-4 Waveform editor
- zoom, pan, start/end markers
- sample-accurate selection where practical
- fade in/out controls
- destructive and non-destructive trim strategy clearly separated

### FR-5 Drum one-shot extraction mode
- detect hit onsets from a recording
- split into candidates
- extract analysis features
- cluster similar events
- classify likely drum categories heuristically
- choose best exemplar per category
- auto-assign to 16 pads

### FR-6 Melodic chop mode
- transient slice
- silence slice
- fixed grid slice
- manual markers
- assign to pads starting from selected pad or next available pad

### FR-7 Pad management
- 16 visible pads
- pad name and color
- sample replace, clear, duplicate, swap
- one-shot or gated playback mode
- root note metadata for melodic samples

### FR-8 Export
- export kit folder with copied audio assets
- export pad map metadata JSON
- provide deterministic file naming
- support later research path for native Maschine format writing

## Non-functional requirements
- responsive waveform editing on typical modern Macs
- modular DSP code
- deterministic export results
- non-destructive original source preservation
- no hidden file rewrites without user consent

## Drum class heuristics for V1
Target labels:
- kick
- snare
- closed_hat
- open_hat
- clap
- low_tom
- mid_tom
- high_tom
- rim
- perc
- crash
- ride
- fx

## Suggested default 4x4 mapping
1 kick
2 snare
3 closed hat
4 open hat
5 low tom
6 mid tom
7 high tom
8 clap
9 rim
10 perc 1
11 perc 2
12 shaker/tamb
13 crash
14 ride
15 fx
16 alt/best extra

## Success criteria for MVP
- record audio from chosen input without routing confusion
- import files by drag and drop
- create usable chopped drum kit from a rhythm machine recording
- manually refine any sample
- export a logically organized kit in under 30 seconds
