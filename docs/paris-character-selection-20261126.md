# Paris character selection - November 2026

Accounts show ten characters in two pages of five. The Paris logo, gold arrows,
page counter and soft gold footer light are included with their editable SVG
artwork. UI labels use ASCII: MENU and 5 personajes por pagina.

The original account slot remains the identity for creating, selecting, deleting
and synchronizing equipment. Only the display position is mapped modulo five.
Changing pages clears the selection and hides the other page's characters,
horses, pets and Dark Spirit without discarding their equipment or slot data.
The native list accepts C1 and C2 envelopes, retaining the original records.
All seven base classes are enabled without character-level prerequisites.

OpenGL also restores the original launcher endpoint when selecting another
server. A session generation prevents messages already drained from the previous
connection from being applied after the scene is released.

Validation: both Windows builds succeeded; the RML syntax, theme, geometry and
layout checks passed; native session tests covered endpoint ownership, repeated
restoration, in-flight reset, new arrivals and FIFO ordering. Both clients were
visually confirmed. Start local tests through Jugar.exe.

Windows release 2026.11.26.2 reuses the incremental OpenGL and Vulkan ZIPs under
releases/2026.11.26.1. Both update manifests stay below the 8 MiB limit of earlier
launchers. The ZIP catalog retains only Path, Size and Sha256 for merge identity;
the main manifest remains authoritative for file URLs and client selection.
Fresh and incremental launcher checks cover both clients without loose files.
