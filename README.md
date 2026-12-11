<div align="center">
  <h1>Body Harvest (N64) — Golem Project</h1>
  <p>
    <img src="docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
</div>

---

**`bodyharvest64-golem`** is the Golem repository for **Body Harvest** — Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, hardware docs, and native Windows PC port for **Body Harvest** (NTSC-U).

> **Start Here:** New to this codebase? Read the plain-English **[Explorer's Guide (`docs/GUIDE.md`)](docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Current Progress

- **C99 Source Units:** `246` clean files (`136,011` lines, `0` lint findings)
- **Functions & Symbols:** `2,716` semantic C99 functions / `3,037` named symbols
- **Recovered Types:** `1,736` structs / `11,703` named fields / `3,142` named globals

## Subsystem Map (`src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`src/game/ai/`](src/game/ai/) | 22 | Enemy/NPC behavior states, pathing, and encounter drops |
| [`src/game/audio/`](src/game/audio/) | 9 | Sound banks, N64 AL/audio DMA channels, voice streams, and music playback |
| [`src/game/boot/`](src/game/boot/) | 3 | Main loop, RDP/RSP/VI DMA setup, display buffers, and scene submission |
| [`src/game/comms/`](src/game/comms/) | 5 | Comms subsystem routines and state |
| [`src/game/core/`](src/game/core/) | 17 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`src/game/cutscene/`](src/game/cutscene/) | 22 | Cutscene subsystem routines and state |
| [`src/game/eras/`](src/game/eras/) | 41 | Eras subsystem routines and state |
| [`src/game/frontend/`](src/game/frontend/) | 21 | Frontend subsystem routines and state |
| [`src/game/player/`](src/game/player/) | 16 | Player state machine, actions, and movement physics |
| [`src/game/render/`](src/game/render/) | 37 | Scene rendering, particle emitters, lighting, and draw queues |
| [`src/game/vehicles/`](src/game/vehicles/) | 15 | Vehicles subsystem routines and state |
| [`src/game/world/`](src/game/world/) | 38 | World state, sound bank/save tasks, pad polling, and channel management |

## Repository Structure

- `src/game/` — Clean-room semantic C99 source units organized by subsystem
- `include/` — Game, engine, and subsystem header files
- `config/` — Symbol tables (`symbol_addrs.txt`), function catalogs, and override manifests
- `docs/` — Explorer's Guide (`GUIDE.md`), architecture notes, hardware atlases, and progress badges
- `bridge/` — Auto-generated ABI glue connecting C99 units to a local recompiler (no manual editing needed)
- `pc-port/` — Native Windows C/C++ PC port source (`N64Recomp` + `RT64` + `SDL2` + `Golem Overlay`)

## PC Port & Golem Play

Native Windows x64 PC port in [`pc-port/`](pc-port/) built on `N64Recomp` + `RSPRecomp` + `N64ModernRuntime` + `RT64` + `SDL2` + Golem Overlay (`F1` settings, Controller/Rumble Combo Pak, quicksave/load, modern/KB+M/classic bindings, menu mouse UX). Compiled builds and mods for **Golem Play** will be published via this repository's GitHub Releases (paired with your own legally dumped NTSC-U `.z64`/`.v64` ROM).

## Legal & Clean-Room Notice

This is an unofficial clean-room project and is not affiliated with or endorsed by the original publisher or rights holders.

This repository contains **no copyrighted game assets, retail binaries, raw disassembly, static recompilation output, or console SDK files**.

To verify or build locally, supply your own legally dumped copy of **Body Harvest (U) [!]** (`body_harvest.z64`):

- **Size:** `12,582,912` bytes
- **SHA-1:** `bbb6666f5014a473747ee4145f036d9fb25d7348`
- **SHA-256:** `d4b2654d6d903e43454bffdf025eeb4a954d8fafefab64dc5f8cf0e6dd392a74`
