# Body Harvest (U) [!] â€” Explorer's Guide

A plain-English map of the **Body Harvest (U) [!]** semantic C99 codebase for researchers, modders, and contributors.

## Quick Stats

- **Source Units:** `246` C99 files (`136,011` lines, `0` readability lint findings)
- **Functions & Symbols:** `2,716` lifted functions / `3,037` named symbols
- **Recovered Types:** `1,736` structs, `11,703` named fields, `3,142` named globals

## Where to Find Things (`src/game/`)

| Subsystem | Files | What It Controls | Example Entry Points |
|---|---:|---|---|
| [`ai/`](../src/game/ai/) | 22 | Enemy/NPC behavior states, pathing, and encounter drops | `AlienHarvesters_133`, `AlienHarvesters_134`, `AlienHarvesters_135` |
| [`audio/`](../src/game/audio/) | 9 | Sound banks, SPU2 channels, voice streams, and music playback | `Audio_Routine_042`, `Audio_Routine_043`, `Audio_Routine_044` |
| [`boot/`](../src/game/boot/) | 3 | Main loop, GS/VIF1 DMA setup, display buffers, and scene submission | `BhOverlay_InvokeActiveEntry`, `BhEra_DispatchOp`, `entrypoint` |
| [`comms/`](../src/game/comms/) | 5 | Comms subsystem routines and state | `Comms_Routine_010`, `Comms_Routine_011`, `Comms_Routine_012` |
| [`core/`](../src/game/core/) | 17 | Core engine tasks, draw slots, overlays, and mesh submission | `Core_Routine_038`, `Core_Routine_039`, `Core_Routine_040` |
| [`cutscene/`](../src/game/cutscene/) | 22 | Cutscene subsystem routines and state | `Cs_Task_057`, `Cs_Task_058`, `Cs_Task_059` |
| [`eras/`](../src/game/eras/) | 41 | Eras subsystem routines and state | `America_DispatchScriptOp`, `America_Task_001`, `America_Task_002` |
| [`frontend/`](../src/game/frontend/) | 21 | Frontend subsystem routines and state | `Fe_OverlayEntry`, `Fe_Task_001`, `Fe_Task_002` |
| [`player/`](../src/game/player/) | 16 | Player state machine, actions, and movement physics | `PlayerControl_001`, `PlayerControl_002`, `PlayerControl_003` |
| [`render/`](../src/game/render/) | 37 | Scene rendering, particle emitters, lighting, and draw queues | `CameraAnd_001`, `CameraAnd_002`, `CameraAnd_003` |
| [`vehicles/`](../src/game/vehicles/) | 15 | Vehicles subsystem routines and state | `VehiclePhysics_133`, `VehiclePhysics_134`, `VehiclePhysics_135` |
| [`world/`](../src/game/world/) | 38 | World state, sound bank/save tasks, pad polling, and channel management | `BuildingsAnd_001`, `BuildingsAnd_002`, `BuildingsAnd_003` |

## Repository Layout Explained

- **`src/game/`** â€” The readable C99 game code, organized by subsystem folder. Every file is standard C99 with named functions, structs, and fields.
- **`include/`** â€” Header files (`*.h`) defining recovered game structs, constants, and function prototypes, mirroring `src/game/`.
- **`config/symbol_addrs.txt`** â€” Master address-to-name map (`Symbol = 0xADDR;`) for every function and global variable. Ideal for importing into Ghidra or Binary Ninja.
- **`bridge/`** â€” Auto-generated ABI glue (`semantic_bridge.c` / `.h`) that connects these C99 functions to a local static recompiler. You do **not** need to read or edit these files to understand the game.
- **`docs/`** â€” Progress telemetry (`progress/`), hardware/memory documentation, and this guide.

## Browsing & Local Syntax Check

- **Search a function or global address:** look up any name in `config/symbol_addrs.txt` (or `config/functions_catalog.json`).
- **Compile-check any C file locally** (requires Clang):

```sh
clang -std=gnu99 -fsyntax-only -Wall -Wextra -Werror -Iinclude -Isrc/game src/game/<subsystem>/<file>.c
```

