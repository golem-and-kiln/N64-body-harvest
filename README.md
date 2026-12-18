<div align="center">
  <h1>Body Harvest (N64)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src=".github/badges/badge-decomp.svg" alt="Decomp Status" />
    <img src=".github/badges/badge-pc-port.svg" alt="PC Port Status" />
    <br />
    <img src=".github/badges/badge-playable.svg" alt="Playable" />
    <img src=".github/badges/badge-finished.svg" alt="Finished" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><img src="https://raw.githubusercontent.com/Golem-and-Kiln/golem/main/src/Assets/golem-logo.png" alt="Golem Logo" width="80" /></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

> [!IMPORTANT]
> **Not a Vanilla Recomp:** This is a **heavily modded PC port** built to the personal standards of [SheeshFr](https://github.com/sheeshfr), the author of all these projects. **Do not come looking for a vanilla experience.** If this game doesn't have a vanilla recomp yet and you want one, I am not going to make a vanilla PC port for you — use **[Kiln](https://github.com/Golem-and-Kiln/kiln)** to make it yourself.

---

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`kiln_decomp/docs/GUIDE.md`)](kiln_decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- 246 files totaling 136,011 lines of code
- 2,716 functions with 3,037 symbols named
- 1,736 structs, 11,693 fields, 3,142 globals

| Folder | Files | Purpose |
|---|---:|---|
| [`kiln_decomp/src/game/ai/`](kiln_decomp/src/game/ai/) | 22 | Enemy/NPC behavior states, pathing, and encounter drops |
| [`kiln_decomp/src/game/audio/`](kiln_decomp/src/game/audio/) | 9 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`kiln_decomp/src/game/boot/`](kiln_decomp/src/game/boot/) | 3 | Main loop, display setup, DMA, and scene submission |
| [`kiln_decomp/src/game/comms/`](kiln_decomp/src/game/comms/) | 5 | Comms subsystem routines and state |
| [`kiln_decomp/src/game/core/`](kiln_decomp/src/game/core/) | 17 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`kiln_decomp/src/game/cutscene/`](kiln_decomp/src/game/cutscene/) | 22 | Cutscene subsystem routines and state |
| [`kiln_decomp/src/game/eras/`](kiln_decomp/src/game/eras/) | 41 | Eras subsystem routines and state |
| [`kiln_decomp/src/game/frontend/`](kiln_decomp/src/game/frontend/) | 21 | Frontend subsystem routines and state |
| [`kiln_decomp/src/game/player/`](kiln_decomp/src/game/player/) | 16 | Player state machine, actions, and movement physics |
| [`kiln_decomp/src/game/render/`](kiln_decomp/src/game/render/) | 37 | Scene rendering, particle emitters, lighting, and draw queues |
| [`kiln_decomp/src/game/vehicles/`](kiln_decomp/src/game/vehicles/) | 15 | Vehicles subsystem routines and state |
| [`kiln_decomp/src/game/world/`](kiln_decomp/src/game/world/) | 38 | World state, sound bank/save tasks, and channel management |

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
