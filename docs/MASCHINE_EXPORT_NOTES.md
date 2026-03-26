# Maschine Export Notes

## Practical stance
Native Instruments Maschine uses a 16-sound group model that aligns well with this app's 4x4 kit concept. The safest v1 export path is to generate a deterministic folder structure and metadata that mirrors that pad logic.

## V1 export
Export:
- `KitName/`
- `KitName/Samples/Pad01_Kick.wav`
- `KitName/Samples/Pad02_Snare.wav`
- ...
- `KitName/KitName.kit.json`
- `KitName/Preview/`

Metadata should include:
- pad index
- sample filename
- pad label
- playback mode
- trim start/end
- fade in/out
- root note
- choke group

## Native format research path
Do not assume third-party generation of `.mxsnd` or `.mxgrp` is safe until proven.

Recommended path:
1. Save known-good Maschine groups created by the user.
2. Compare structures across small changes.
3. Determine whether they are text, binary, compressed, checksummed, or partially opaque.
4. If possible, build a template patcher rather than a fully synthetic writer.
5. Keep export abstraction clean so this can be swapped in later.

## UX recommendation
Label export options clearly:
- `Maschine-Friendly Folder Export`
- `Native Maschine Export (Experimental)`

Hide experimental export unless the writer is validated.
