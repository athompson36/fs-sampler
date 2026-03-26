# Model Sketches

## Session
- sessionId
- name
- createdAt
- sampleRate
- sourceFiles[]
- kits[]

## SourceAudioFile
- id
- path
- channelMode
- originalSampleRate
- duration
- waveformCachePath

## DerivedSample
- id
- sourceFileId
- startSample
- endSample
- fadeInSamples
- fadeOutSamples
- normalized
- rootNote
- bpm

## Pad
- index
- label
- color
- sampleId
- chokeGroup
- playbackMode

## Kit
- id
- name
- pads[16]
