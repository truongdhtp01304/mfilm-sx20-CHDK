<div align="center">

<img src="docs/images/mfilm.png" width="112" alt="M-Film">

# M-Film CHDK for Canon PowerShot SX20 IS

**Shoot and develop 3D LUT film prints right on your Canon PowerShot SX20 IS (`GM1.02D`).**

Hardware-tested port of [M-Film CHDK](https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK) for DIGIC 4 / DryOS r39.<br>
Reads 12-bit CHDK `.DNG`, develops 4:3 `S / M / L` JPEGs at Q95, writes Exif 2.21, copies to `DCIM`, and previews full-screen in VRAM.

[![Camera: Canon SX20 IS](https://img.shields.io/badge/Camera-Canon%20SX20%20IS%20(102d)-181614?style=for-the-badge&labelColor=eca834)](https://github.com/truongdhtp01304/mfilm-sx20-CHDK)
[![Status: Hardware Verified](https://img.shields.io/badge/Status-Hardware%20Verified-2e7d32?style=for-the-badge&labelColor=181614)](#hardware-numbers)

[![CHDK 1.7.0 EXMEM](https://img.shields.io/badge/CHDK-1.7.0%20EXMEM-3b352f)](#sd-card-setup)
[![RAW: 12-bit DNG](https://img.shields.io/badge/RAW-12--bit%20CHDK%20.DNG-3b352f)](#what-changed-for-sx20-is)
[![Films: 8 LUTs](https://img.shields.io/badge/films-8%203D%20LUTs-3b352f)](#sd-card-setup)
[![License: GPL-2.0](https://img.shields.io/badge/license-GPL--2.0-3b352f)](LICENSE)

**English** · [Tiếng Việt](README.vi.md) · [How it works](#how-it-works) · [What changed](#what-changed-for-sx20-is) · [Benchmarks](#hardware-numbers) · [Install](#sd-card-setup) · [Build](#build)

<br>

<img src="docs/images/menu-preview.gif" width="720" alt="M-Film CHDK menu preview: loading a film roll and developing on camera">

</div>

> [!NOTE]
> **Upstream credit & scope:** This fork builds on [HNGSeries/mfilm-canon-film-simulation-CHDK](https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK) by [@HNGSeries](https://github.com/HNGSeries) under GPL-2.0. Non-SX20 camera docs and DIGIC 7 core files are removed to keep this repo focused on the **Canon PowerShot SX20 IS (`102d`)**. Outdoor sample photos shot on the SX20 IS will be added next.

## How it works

```mermaid
flowchart LR
    A["1. Load film<br/>(CHDK ALT menu)"] --> B["2. Shoot RAW<br/>(12-bit CHDK .DNG)"]
    B --> C["3. Develop S/M/L<br/>(3D LUT + Q95 + Exif)"]
    C --> D["4. View print & PLAY<br/>(360x240 VRAM + DCIM)"]
```

- **Non-destructive:** M-Film opens `.DNG` files read-only and saves prints to `A/MFILM/PRINTS/Rnnn/` plus a DCF copy in `A/DCIM/<folder>/MFx_rrff.JPG` for Canon PLAY.
- **Zero-crash DryOS save:** `d45` encodes JPEGs in RAM (`jpg_ram`) instead of calling DryOS `rename()`, preventing the 90% shutdown bug.
- **No external binaries bundled:** Download the 8 film LUTs (`LOOK00.LUT` to `LOOK07.LUT`) from upstream [mfilm-canon-film-simulation releases](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases).

<p align="center">
  <img src="docs/images/ui-preview-strip.svg" width="100%" alt="M-Film CHDK on-camera UI preview: Home, Load Film, and Developing screens">
</p>

## What changed for SX20 IS

| Area | Upstream `v0.1.0-alpha.1` | `sx20-pro-v2` on SX20 IS (`102d`) |
| :--- | :--- | :--- |
| **RAW input** | Native `.CR2` | 12-bit uncompressed CHDK `.DNG` (`src/mfilm_dng.c/.h`, `4008x3012` `RGGB`, `SX20_MATRIX_Q12`) |
| **EXMEM RAM** | `mem_system ~505 KB` (`mem_exmem N/A`) | Custom CHDK 1.7.0 (`OPT_EXMEM_MALLOC=1`) gives `3,980 KB` EXMEM (`maxblk 3,951 KB`) |
| **Step-4 shutdown** | DryOS `rename()` shuts down camera at 90% | Enabled `jpg_ram` on `d45` + flushed trace logs (`T-START` to `T-DONE`) |
| **Sizes & quality** | `S (720x480)` 3:2, Q75 | Full 4:3 `S (800x600)`, `M (1280x960)`, `L (1920x1440)` at JPEG Q95 (4:4:4) |
| **JPEG RAM caps** | `384 KB` | `S: 512 KB`, `M: 1536 KB`, `L: 3072 KB` (prevents `E-MEM` on L frames with LUT) |
| **EXIF & PLAY** | JFIF only, `A/MFILM/PRINTS/` | 144-byte Exif 2.21 `APP1` + DCF copy to `A/DCIM/<folder>/MFx_rrff.JPG` |
| **View print** | Text screen | Full-screen `360x240` DIGIC 4 `UYVYYY` VRAM preview; detects `src_w/src_h` from `band_cb`, reads TIFF `0x0112` orientation from `.DNG`, rotates portrait to centered `204x240` with black bars, writes from `fb + py * vp_bw`, calls `vid_bitmap_refresh()` once per screen entry |

## Hardware numbers

Measured on a physical **Canon PowerShot SX20 IS (`GM1.02D`)** running CHDK `1.7.0 r6358` (`OPT_EXMEM_MALLOC=1`, `DISKBOOT.BIN` `134,537 B`):

- **CPU & I/O (`BENCH.LOG`)**: `71 MIPS` (ARM946E-S), `12,180 KB/s` screen write (48 FPS), `89,775 KB/s` cached memory write, `15,054 KB/s` RAW card write.
- **Memory (`PROBE.LOG`, `MFILM.LOG`)**: `mem_system` holds between `499 KB` and `517 KB` during develop (`400 KB` floor). Free RAM at `T-START` stays at `1,394` to `1,401 KB` across 8 consecutive `L` develops.
- **Develop speed (`L 1920x1440` Q95)**: ~40 seconds per frame, `peak_ram = 381,029 B`, output `1.51 MB` to `2.47 MB`.
- **Sharpness (`MF_1804L` vs `MF_1802S`, normalized `1024x768`)**: overall Laplacian rises from `175.0` to `339.2` (`1.9x`), fine background detail from `110.9` to `583.2` (`5.3x`).
- **3D LUT verification (`LOOK03.LUT` Gold 200 on `MF_1806L.jpg`)**: HSV saturation rises from `0.0869` to `0.1413` (`+62%`), `R/B` moves from `1.0394` to `1.0648`, highlight `p99` compresses from `248.6` to `208.8`.
- **VRAM simulator (`tools/sim_sx20_viewprint.c`)**: `MAE = 0.74/255`, `PSNR = 45.14 dB`, ~28 ms pack time.

## SD card setup

1. Copy custom `DISKBOOT.BIN` (CHDK 1.7.0 built with `OPT_EXMEM_MALLOC=1`) to `E:\DISKBOOT.BIN` and lock the SD write switch for autoboot.
2. Copy `MFILM.FLT` to `E:\CHDK\MODULES\MFILM.FLT`.
3. Download `mfilm-0.2.5-tables.zip` from [HNGSeries/mfilm-canon-film-simulation/releases](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases) and extract `LOOK00.LUT` through `LOOK07.LUT` (`107,819 B` each) into `E:\MFILM\LUT\`.
4. Enable `Save RAW` and `DNG format` in CHDK. Set Canon `My Colors` to `Off/Neutral`, keep ISO between `80` and `200` (max `400`), and turn Flash off. If your CMOS battery is dead, press `MENU` to dismiss Canon's `Set Date/Time` prompt before entering `<ALT>`.

## Build

Requires `gcc-arm-none-eabi-10.3-2021.10` and a local CHDK `1.7.0` source tree (`-mfloat-abi=soft -mgeneral-regs-only`, zero floating point, CHDK 1.7.0 exports only):

```bash
export PATH="$HOME/tools/gcc-arm-none-eabi-10.3-2021.10/bin:$PATH"
cd ~/mfilm-sx20-CHDK
CHDK_SRC="$HOME/chdk-1.7" bash chdk/build_flt.sh build/chdk d45
```

## Key SX20 IS files

- `src/mfilm_dng.h`, `src/mfilm_dng.c`: 12-bit uncompressed `.DNG` reader (`4008x3012` active `RGGB`) and `SX20_MATRIX_Q12`.
- `src/mfilm_config.h`: 4:3 `S/M/L` dimensions and `512/1536/3072 KB` JPEG buffers.
- `src/mfilm_dev_s.c`: Q95 (4:4:4) quantization tables, 144-byte Exif 2.21 `APP1` writer, band hook.
- `src/mfilm_menu.c`, `src/mfilm_roll.c`: `S/M/L` menu unlock and `.DNG` roll scanning.
- `chdk/mfilm_mod.c`: `jpg_ram` on `d45`, trace logs (`T-VP`, `T-PVD`), DCIM copy, `360x240` auto-detect `View print` with DNG orientation support and single-call `vid_bitmap_refresh()`.
- `tools/sim_sx20_viewprint.c`: integer host simulator for DIGIC 4 `UYVYYY` packing.
- `docs/SX20_PRO_ENGINEERING_LOG.md` | `docs/UPSTREAM_CONTRIBUTION_POST.md`: hardware log and upstream PR notes.

## License

GPL-2.0, matching upstream [HNGSeries/mfilm-canon-film-simulation-CHDK](https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK).
