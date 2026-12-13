# Dark Chronicle on PS Vita: performance plan

Goal: a steady 30 frames a second or better on a stock PS Vita (444 MHz CPU, 222 MHz GPU).

Rule for every item: measure before and after, on the Vita itself, by frame time rather than by the draws counter
alone. A merge that runs every frame can cost more than it saves.

## Why draw calls matter here

The PS2 drew the world as streams of small packets, which its graphics hardware took cheaply, and the decompiled game
keeps that shape. On the Vita every draw call costs a roughly fixed slice of CPU time (state setup, texture binding,
command packaging through vitaGL), however few pixels it covers. So the number of calls matters even when each one is
trivial for the GPU. The usual cure is batching: sending many compatible pieces as one call.

Batching can happen at two levels:

1. **In the renderer, as draws are sent.** Consecutive draws with the same texture and state become one call. This
   lives in the Vita renderer (port/vita); upstream's Vulkan renderer would need its own version.
2. **In the game's data, once at load time.** For example, merging a static map piece's meshes by material. This lives
   in ChronicleTwo's shared game code and helps every platform, so it is the best candidate to offer upstream as
   small pull requests with before/after numbers.

Merging must never change draw order where it matters (transparency, outlines).

## Measurements so far (PC build, 2026-12-13)

The overlay's DRAWS figure is 3D mesh draws plus 2D draws (port/src/present.cpp), counted from the display list, not
GPU calls.

Underground Channel, start of floors 1 to 3 (`--jump dungeon:0:N --seed 1`):

| | 3D draws | 2D draws |
|---|---|---|
| Floor 2, normal | 431 | 178 |
| Floor 2, dungeon map switched off | 145 | 178 |
| Floor 1, tutorial text box open | 439 | 429 |

- A floor has 86 map pieces; 8 to 10 are on screen at a time. Off-screen pieces are already skipped (map.cpp
  `CMap::PreDraw`, `CMapParts::InsideScreen`, occluder planes in towns).
- Those 8 pieces cost about 286 draws: roughly 35 meshes each, one per material. A piece is drawn whole when any of
  it is on screen, so a long corridor's far end is drawn too.
- Fog runs from 400 to 1200 units (colour 40,40,60); the camera's far plane is 50000. None of the on-screen pieces at
  these spawn points lay wholly beyond the fog.
- Text is one 2D draw per letter: the tutorial box added about 250 draws; hovering an item in the inventory takes the
  menu from about 374 to 440-480 (Pete's observation).

## Ideas, roughly in order of expected gain

1. **Batch 2D draws in the Vita renderer.** Letters of one font, HUD and menu pieces with the same texture and state,
   drawn back to back, become one call. No visual change. Check what sycorange's renderer already does first.
2. **Merge each dungeon/town map piece's meshes by material when the map loads.** Static geometry; could take ~35
   draws per piece to perhaps 5-10. Shared game code: offer upstream.
3. **Cull inside a map piece.** Test the meshes (or sub-frames) of a large piece against the screen and the fog's far
   distance instead of the whole piece.
4. **Skip what is wholly beyond the fog.** Only where the screen is cleared to the fog colour, so nothing visibly
   changes; otherwise a Vita-only, slightly shorter draw distance matched to the fog.
5. **Leave out costly effects on the Vita** as sycorange's performance mode does (depth-of-field blur, heat haze,
   shadows off by default), and dynamic resolution.
6. **Spread CPU work across cores.** Game, rendering and audio on separate cores (sycorange's layout); look at moving
   per-object culling tests off the game thread.

## Open questions

- Per-draw CPU cost through vitaGL on the Vita: measure with a synthetic test once the renderer is in.
- Whether ChronicleTwo's Vulkan renderer already merges compatible 2D draws (the DRAWS counter would not show it).
- sycorange's Chronicle Vita renderer reports 0 draws (its `ListStats` is a stub), so its counter cannot be compared.

## Memory (Vita3K, 2026-12-13, `--jump dungeon:0:1`)

The newlib heap is 270 MB. Measured with `--env KZ_VITA_MEMLOG=1` (memory marks around each model and the data
index, `port/src/platform/vita_memmark.hpp`) and `KZ_VITA_MEMLOG=2` (every live heap block of 256 KB or more, with
where it was allocated, in memlog.txt; `port/vita/tools/symbolize.sh` names them).

Done so far:
- PS2 memory pools at the Vita's 1.5x retail (`ArenaScale` everywhere; ChronicleTwo used the raw multiplier, 3x):
  82 MB -> 42 MB.
- Texture decode cache 64 MB -> 16 MB on the Vita.
- Parsed model documents: the newest 4 kept on the Vita (every one ever read was kept).
- glTF read in place (one copy fewer at load).
- simdjson sizes its buffers from the document (`simdjson-vita-memory.patch`): Max's 13.7 MB glTF needed one
  110 MB block plus 78 MB more; now a few tens of MB.

Underground Channel floor 1 after loading, 216 MB in use:

| What | MB |
|---|---|
| PS2 memory pools (arenas) | 42 |
| Data index (86,597 files in data.zip) | 59 |
| Max's model (mainchr/c01_base2: 1,150 animations, 61,758 accessors) | 48 |
| Map pieces (302 glTF documents) | 28 |
| Dungeon articles and effects (39) | 11 |
| Monsters (3) | 6 |
| Max's clothes, weapon, other parts | 6 |
| Everything else (fonts, scripts, sound, textures) | ~16 |

Next candidates:
1. The data index: about 680 bytes per file. Each name is stored four or five times (zip entry, mount entry, mount
   lookup key, data index key, data index relative path) and every entry keeps a ~90-byte "stamp" string that could
   be built when asked for. Target: well under 20 MB.
2. Max's 48 MB: whether the parsed glTF must stay alive after the game has built its own motion data from it.
3. Map pieces: the same question per piece.
