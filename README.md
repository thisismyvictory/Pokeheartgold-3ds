# Pokémon HeartGold: Nintendo 3DS Native Port (WIP)

A native Nintendo 3DS port of **Pokémon HeartGold**, built upon the [pret/pokeheartgold](https://github.com/pret/pokeheartgold) decompilation project and adapted from the *Platinum3HDS* 3DS port architecture.

All C game code is compiled natively for the 3DS ARM11 CPU alongside NitroSystem and NitroSDK components, with DS hardware emulation provided by `platform/` and GPU rendering via `libctru` / `citro3d`.

> **Disclaimer:** No game data, ROMs, or copyrighted assets are included in this repository. You must supply your own legally dumped **Pokémon HeartGold (USA)** ROM to extract the required `romfs/` filesystem at build time.

---

## Current Status (Work in Progress)

| Component | Status | Notes |
| :--- | :--- | :--- |
| **Boot & Intro** | Playable | Boots into copyright, Game Freak intro, and 3D Ho-Oh opening scene (minor 3D polygon edge artifacts). |
| **Title & Menus** | In Progress | Debugging `2DGfxResObjMan` NULL pointer / VRAM heap allocation on menu transitions. |
| **Overworld** | Playable | Maps load and render; currently fixing 2D character sprite/palette VRAM loading (black sprites). |
| **2D / 3D Engines** | Functional | GPU-composited 2D layers (`gpu2d_3ds.c`) and citro3d 3D geometry pipeline (`gpu3d_3ds.c`). |
| **Sound & Save** | Functional | ARM7 sound driver running on 3DS audio thread (NDSP); 512KB flash save support (`sdmc:/3ds/`). |
| **Wireless / GBA** | Stubbed | Offline stubs for Wi-Fi, local wireless, Pokéwalker, and GBA slot (`CTRDG`). |

---

## Building from Source

### Prerequisites
* **devkitPro** with `3ds-dev` (`arm-none-eabi-gcc`, `libctru`, `citro3d`, `picasso`)
* Python ≥ 3.12
* Extracted `romfs/` from a clean **Pokémon HeartGold (USA)** `.nds` ROM

### Steps
1. Extract your ROM assets into `romfs/`:
   ```bash
   python3 tools/extract_rom.py "/path/to/Pokemon - HeartGold Version (USA).nds" romfs
   ```

2. Compile the `.3dsx` executable:
   ```bash
   make -j$(nproc)
   ```

This outputs `pokeplatinum.3dsx` (renameable to `HeartGold3HDS.3dsx`), ready to run on real hardware via the Homebrew Launcher or on the Azahar emulator.

---

## Credits & Acknowledgements

* [pret/pokeheartgold](https://github.com/pret/pokeheartgold) — For the complete Pokémon HeartGold decompilation.
* Platinum3HDS — For the original Nintendo 3DS hardware abstraction layer (`platform/`), GPU compositors, and NitroSDK/NitroSystem porting framework.
