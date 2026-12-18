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

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- 246 files totaling 136,011 lines of code
- 2,716 functions with 3,037 symbols named
- 1,736 structs, 11,693 fields, 3,142 globals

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

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
