# LVGL demo (RTL8773G) - GCC Build Guide

## Prerequisites

* Arm GNU Toolchain **13.2.rel1** (arm-none-eabi) on `PATH`. GCC 12.2 cannot
  encode the conditional VFP instructions LVGL's math produces. Check with
  `arm-none-eabi-gcc --version` (expect `13.2.1`).
* Ninja and CMake >= 3.24 (`--fresh` is used below).

## Build

Run from the **SDK root** (`sdk/`):

```bash
cmake -G Ninja -B build --fresh \
      -D kconfig_path="./board/evb/lvgl_rtl87x3g/gcc/defconfig.RTL8773G.lvgl_demo_dual_bank0" \
      -D compile_lib_only=OFF -D IS_CHECK_FLOW=OFF
cmake --build build          # same as: ninja -C build
```

* `--fresh` clears the cached configuration. Keep it, or pass cache values
  explicitly - a reused `build/` silently keeps old `CACHE` values.
* Never run two builds in the same `build/` directory.
* Bank1 variant: `defconfig.RTL8773G.lvgl_demo_dual_bank1`.

## Cache options

| Variable | Default | Note |
|---|---|---|
| `LVGL_OPT_LEVEL` | `-Ofast` | Same level as the Zephyr `samples/lvgl` reference, so benchmark figures are comparable. `-O2` / `-Os` produce smaller images if flash is tight. |

## Output

`sdk/board/evb/lvgl_rtl87x3g/gcc/bin/RTL8773G.lvgl_demo_dual_bank0/`

| File | Description |
|---|---|
| `lvgl_demo_bank0.bin` | raw image |
| `lvgl_demo_bank0.elf` / `.map` / `.disasm` | debugging |
| `lvgl_demo_bank0_MP-v<ver>-<commit>-<md5>.bin` | **flash this** - MP header + ECDSA image header + payload |

Keep the generated name: the download tool parses the
`_MP-v<version>-<commit>-<md5>.bin` pattern.

## Flashing notes

* The app must fit the APP partition recorded in the `OTAHeader_Bank0` that is
  flashed on the device (`0x169000` = 1444 KiB with the current header).
  What is compared is the MP header length field, i.e. `file size - 512`.
  An oversized image is refused before the app runs:
  `[BOOT] IMG ERR, id: 0x2793 (IMG_MCUAPP), err: 0x8 (IMG_CHECK_ERR_VERIFY)`.
* Changing that limit means flashing a different OTA header (plus a matching
  `rcfg` and DSP images), not changing the build.
* The MDK project stays at project-level `-Os`. `-O3` / `-Ofast` also build,
  but the HAL mis-behaves at run time, so do not raise the MDK level.
* Flash map used by GCC and by the download tool:
  `sdk/bin/rtl87x3g/flash_map_config/16M/flash_16M/flash_map.h` (dual bank).
  The MDK project puts its own `mdk/firmware/` first on the include path and
  therefore compiles against `mdk/firmware/flash_map.h`; the two must stay
  byte-identical, or drop `firmware` from the MDK include path.

## Runtime configuration

* PSRAM (SPIC1 `0x22000000`, SPIC3 `0x24000000`) is mapped non-cacheable
  (`MPU attr 0x44`) in `app_lower_init.c`, as in the Zephyr reference, so the
  LCDC DMA needs no cache maintenance on the flush path.
* LVGL uses a 96 KB static pool plus 3 MB of SPIC1 PSRAM registered with
  `lv_mem_add_pool()`; frame buffers sit at `0x22000000`
  (`SCHEME_PSRAM_DIRECT`).
* Boot prints 1 MB throughput sweeps for SPIC1, SPIC3 and NOR flash.
