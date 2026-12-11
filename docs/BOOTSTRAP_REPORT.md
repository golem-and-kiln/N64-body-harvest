# N64 Semantic Bootstrap — Body Harvest (`NBHE`)

- **ROM (Read-Only):** `Body Harvest (U) [!].v64` (12.0 MiB, `v64 (byte-swapped)`, `.z64` SHA-1 `bbb6666f5014a473747ee4145f036d9fb25d7348`)
- **CIC / Entry:** `CIC-6102 / 7101` | `0x80000400`
- **Source Compiler Fingerprint:** `IDO` (semantic host build uses `clang -std=gnu99`)
- **Code Span:** `~1428 KB` `.text` across `11` regions (`3331` `jr $ra`, `2301` non-leaf prologs)
- **Markers:** MIO0(161)

## Semantic-Only Workflow
1. Generate the untouched `N64Recomp` + `RT64` oracle inside `recomp/`.
2. Quarantine `libultra` / RSP microcodes / decompression first in `config/symbol_addrs.txt`.
3. Lift studio C99 into `decomp/src/game/` via `splat64` + `m2c` + Ghidra 12.2 (`MIPS:BE:32:default`).
4. Register lifted functions in `config/overrides.json` and run `python tools/decomp_tools.py bridge`.
5. Run `python tools/decomp_tools.py verify --observer` after each milestone.
