# Paris client release 2026.11.22.1

Crywolf uses the Paris battle panel, altar contract dialog, results, and compact
clock. Expanded panels hide the shortcut rail; minimizing restores it. The skin
has transparent outer edges, live game text, and independent close/toggle actions.
Vulkan loads the atlas through the OZT-aware texture pipeline using its TGA name.
Supporting labels and clocks use the compact OpenGL-style typography; results
retain the larger display heading.

OpenGL cinematic actors turn toward their destination and all wave actors advance
on each frame. A stalled sequence releases the camera. The user confirmed that
both clients now complete the Crywolf cinematic; a small Vulkan delay was accepted.
The altar circle colour/brightness still differs between renderers and remains open.

Both clients built successfully. Cinematic progress/direction tests passed; the
launcher selected one ZIP and verified all 26 files in the published 23,048,989-byte
patch. Public R2 download was checked against SHA256. Build output, diagnostics,
accounts and private settings are not distributed in this repository.
