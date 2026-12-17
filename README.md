<div align="center">
  <h1>Body Harvest (N64)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src="Kiln%20Decomp/docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="Kiln%20Decomp/docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="Kiln%20Decomp/docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

---

**`bodyharvest64`** splits the clean vanilla decompilation and the native PC port / mods into two unmistakable top-level folders for **Body Harvest** (N64):

| Folder | Purpose |
|---|---|
| **[`Kiln Decomp/`](Kiln%20Decomp/)** | Clean-room vanilla semantic C99 decompilation (`src/`, `include/`, `config/`, `docs/`, `bridge/`) &mdash; kept strictly separate from PC port changes and mods so researchers can inspect or appraise the vanilla decomp directly. |
| **[`Golem PC Port/`](Golem%20PC%20Port/)** | Native PC port source, HAL, patches, CMake build configuration, and siloed `mods/` built with **Kiln** for **Golem**. |

Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and hardware documentation live under **`Kiln Decomp/`**, while the native PC port source and mods live under **`Golem PC Port/`**.

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- **C99 Source Units:** `246` clean files (`136,011` lines, `0` lint findings)
- **Functions & Symbols:** `2,716` semantic C99 functions / `3,037` named symbols
- **Recovered Types:** `1,736` structs / `11,693` named fields / `3,142` named globals

## Subsystem Map (`Kiln Decomp/src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`Kiln Decomp/src/game/ai/`](Kiln%20Decomp/src/game/ai/) | 22 | Enemy/NPC behavior states, pathing, and encounter drops |
| [`Kiln Decomp/src/game/audio/`](Kiln%20Decomp/src/game/audio/) | 9 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`Kiln Decomp/src/game/boot/`](Kiln%20Decomp/src/game/boot/) | 3 | Main loop, display setup, DMA, and scene submission |
| [`Kiln Decomp/src/game/comms/`](Kiln%20Decomp/src/game/comms/) | 5 | Comms subsystem routines and state |
| [`Kiln Decomp/src/game/core/`](Kiln%20Decomp/src/game/core/) | 17 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`Kiln Decomp/src/game/cutscene/`](Kiln%20Decomp/src/game/cutscene/) | 22 | Cutscene subsystem routines and state |
| [`Kiln Decomp/src/game/eras/`](Kiln%20Decomp/src/game/eras/) | 41 | Eras subsystem routines and state |
| [`Kiln Decomp/src/game/frontend/`](Kiln%20Decomp/src/game/frontend/) | 21 | Frontend subsystem routines and state |
| [`Kiln Decomp/src/game/player/`](Kiln%20Decomp/src/game/player/) | 16 | Player state machine, actions, and movement physics |
| [`Kiln Decomp/src/game/render/`](Kiln%20Decomp/src/game/render/) | 37 | Scene rendering, particle emitters, lighting, and draw queues |
| [`Kiln Decomp/src/game/vehicles/`](Kiln%20Decomp/src/game/vehicles/) | 15 | Vehicles subsystem routines and state |
| [`Kiln Decomp/src/game/world/`](Kiln%20Decomp/src/game/world/) | 38 | World state, sound bank/save tasks, and channel management |

## Golem PC Port Contents (`Golem PC Port/`)

Native Windows x64 PC port source (port/, game/, patches/, CMakeLists.txt).

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
