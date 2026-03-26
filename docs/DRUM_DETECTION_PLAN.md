# Drum One-Shot Detection Plan

## Goal
Take a recorded rhythm pattern and derive the cleanest representative one-shot for each detectable drum voice.

## Pipeline
1. Preprocess audio
   - mono sum for analysis when useful
   - high-pass DC cleanup
   - optional level normalization for analysis only

2. Onset detection
   - energy flux / spectral flux
   - adaptive threshold
   - merge overly close duplicate detections

3. Segment extraction
   - include configurable pre-attack and post-tail windows
   - reject segments shorter than minimum duration

4. Feature extraction
   - RMS / peak
   - spectral centroid
   - spectral rolloff
   - low-band energy ratio
   - zero crossing rate
   - decay slope
   - transient sharpness
   - pitch estimate when meaningful

5. Clustering
   - unsupervised cluster similar hits
   - merge near-duplicate clusters if needed

6. Heuristic labeling
   - kick: high low-band energy, low centroid, sharp onset, short-medium decay
   - snare/clap: broadband noise/transient body in mids
   - closed hat: bright, short, noisy
   - open hat/crash: bright with longer tail
   - toms: stronger fundamental/body with lower centroid than hats

7. Candidate ranking
   Best exemplar score factors:
   - not clipped
   - strong SNR
   - isolated hit
   - stable envelope
   - typical class feature profile

8. Pad assignment
   - map labels to default modern 4x4 layout
   - unclassified extras go to later pads

## User control points
- sensitivity
- minimum time between hits
- tail length
- choose best-of-cluster manually
- lock classifications before export
