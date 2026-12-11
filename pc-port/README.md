# Body Harvest (U) [!] — Native Windows PC Port

Standalone native Windows PC port of **Body Harvest (N64, NBHE)** powered by `N64Recomp` + `RSPRecomp` (`aspMain`) + `N64ModernRuntime` (`ultramodern` / `librecomp`) + `RT64` Vulkan/SPIR-V + `SDL2` + `Dear ImGui`.

## Features
- **ROM-Free Repository:** Loads your retail `.v64`/`.z64`/`.n64` ROM read-only in memory (`0` ROM bytes stored inside `pc port/` or `releases/`).
- **RT64 Hardware Renderer:** Borderless Native Resolution default, 16:9 widescreen, high-precision framebuffer, MSAA 1x/2x/4x/8x, live settings hot-reload.
- **Audio (`aspMain` + SDL2):** Static `RSPRecomp` audio microcode + SDL2 22/44.1 kHz output with volume/mute & F8 fast-forward lockstep pitch/averaging.
- **Controls & Saves:** Retro N64, Modern Twin Stick, Mouse & Keyboard, and Custom bindings, Port 0 Combo Pak (Controller Pak + Rumble Pak under `userdata/memcard/`) + 4 Kbit EEPROM.
- **Hotkeys:** `F1` Settings Overlay, `F5`/`F9` `miniz`-compressed RDRAM+overlay Quick Save/Load, `F8` Fast-Forward (`3.0x`), `F11` Fullscreen toggle, `F12` Bug Report ZIP (`userdata/reports/`).

## Build
```powershell
cmake --preset windows-clang-release
cmake --build build --parallel
```
Output executable: `out/BhPort.exe` (+ `out/SDL2.dll`).

## License
GNU General Public License v3.0 — see `LICENSE`.
