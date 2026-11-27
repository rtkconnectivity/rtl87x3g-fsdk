# HoneyGUI (RTL8773G) - GCC Build Guide

## Prerequisites

* Arm GNU Toolchain **13.2.rel1** (arm-none-eabi) on `PATH`. GCC 12.2 cannot
  encode the conditional VFP instructions the GUI code produces. Check with
  `arm-none-eabi-gcc --version` (expect `13.2.1`).
* Ninja and CMake >= 3.24 (`--fresh` is used below).

## Build

Run from the **SDK root** (`sdk/`):

```bash
cmake -G Ninja -B build --fresh \
      -D kconfig_path="./board/evb/honeygui_rtl87x3g/gcc/defconfig.RTL8773G.16M_bank0" \
      -D compile_lib_only=OFF -D IS_CHECK_FLOW=OFF
cmake --build build          # identical to: ninja -C build
```

* `--fresh` clears the cached configuration; a reused `build/` silently keeps
  old `CACHE` values. Either keep it, or pass values explicitly.
* Never run two builds in the same `build/` directory.
* Bank1 variant: `defconfig.RTL8773G.16M_bank1`.

## Output

`sdk/board/evb/honeygui_rtl87x3g/gcc/bin/RTL8773G.16M_bank0/`

| File | Description |
|---|---|
| `honeygui_bank0.bin` | raw image |
| `honeygui_bank0.elf` / `.map` / `.disasm` | debugging |
| `honeygui_bank0_MP-v<ver>-<commit>-<md5>.bin` | **flash this** - ~485 KB |

Keep the generated name: the download tool parses the
`_MP-v<version>-<commit>-<md5>.bin` pattern.

## Flashing notes

* The app must fit the APP partition recorded in the `OTAHeader_Bank0` flashed
  on the device (`0x169000` = 1444 KiB with the current header). Oversized
  images are refused before the app runs with
  `[BOOT] IMG ERR, id: 0x2793 (IMG_MCUAPP), err: 0x8 (IMG_CHECK_ERR_VERIFY)`.
* Flash map: GCC uses
  `sdk/bin/rtl87x3g/flash_map_config/16M/flash_16M/flash_map.h`. This board's
  MDK project does not put `mdk/firmware/` on its include path, so both
  toolchains compile against that same file. Keep `mdk/firmware/flash_map.{h,ini}`
  identical anyway - the download tool reads them.

