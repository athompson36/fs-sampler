# Architecture

## High-level modules

### 1. Audio Engine
Responsibilities:
- device enumeration
- input channel selection
- transport/record management
- input monitoring
- file writing

Suggested classes:
- `AudioDeviceService`
- `RecordingEngine`
- `InputRoutingModel`
- `MonitorBus`

### 2. Sample Library / Session Model
Responsibilities:
- track imported and recorded assets
- maintain session state
- reference source file locations and derived edits

Suggested classes:
- `Session`
- `SourceAudioFile`
- `DerivedSample`
- `Pad`
- `Kit`

### 3. Waveform + Editing Engine
Responsibilities:
- waveform summary generation
- marker editing
- fades
- trim previews

Suggested classes:
- `WaveformOverview`
- `TrimRegion`
- `FadeSettings`
- `SampleEditorController`

### 4. Analysis Engine
Responsibilities:
- onset detection
- segmentation
- feature extraction
- clustering
- heuristic labeling
- candidate ranking

Suggested classes:
- `OnsetDetector`
- `Segmenter`
- `FeatureExtractor`
- `DrumClusterer`
- `DrumClassifier`
- `CandidateRanker`

### 5. Pad Assignment Engine
Responsibilities:
- logical pad placement
- fill-open-pad behavior
- replace-selected-pad behavior
- conflict handling

Suggested classes:
- `PadAssignmentService`
- `DrumLayoutStrategy`
- `MelodicLayoutStrategy`

### 6. Export Engine
Responsibilities:
- flatten sample edits to rendered WAVs
- copy kit assets
- serialize metadata
- future native Maschine research abstraction

Suggested classes:
- `KitExporter`
- `MaschineFriendlyExporter`
- `MaschineNativeExportResearchAdapter`

## Data flow
1. User records or imports audio.
2. Audio is stored as source material.
3. User enters drum or melodic chop mode.
4. Analysis engine creates segments.
5. User reviews and optionally edits segments.
6. Pad assignment engine maps results to kit pads.
7. Final export renders trimmed/faded sample assets and metadata.

## File philosophy
Preserve:
- original recordings untouched
- edits as metadata until final render/export where possible

## UI layers

### Main panes
- device/record panel
- waveform editor
- mode controls (drum/melodic/manual)
- pad grid
- inspector/export panel

### Suggested UX flow
- choose input
- record or drop file
- select mode
- auto-chop
- review hits/slices
- assign to pads
- trim/fade per pad
- export kit

## Future-proofing
Keep all classifier and export logic behind interfaces so v1 heuristics can later be upgraded without rewriting the app shell.
