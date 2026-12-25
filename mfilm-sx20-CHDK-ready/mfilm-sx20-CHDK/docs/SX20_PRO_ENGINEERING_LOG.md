# Engineering Log: SX20 IS Pro Port (`sx20-pro-v2`)

Hardware: Canon PowerShot SX20 IS (`GM1.02D`), DIGIC 4, DryOS r39, ARM946E-S (`71 MIPS`), 12.1 MP CCD (`4080x3048` raw, `4008x3012` active `RGGB`).

## 1. EXMEM unlock
Stock CHDK 1.7.0 on `sx20 102d` showed `mem_system = 505 KB` and `mem_exmem = N/A`. I rebuilt CHDK 1.7.0-6358 with `OPT_EXMEM_MALLOC=1` (`DISKBOOT.BIN`, `134,537 B`). `PROBE.LOG` confirmed `mem_system = 561 KB` and `mem_exmem = 3,980 KB` (`maxblk 3,951 KB`).

## 2. Step-4 DryOS shutdown fix
Direct `rename()` in Step 4 shut down the camera at 90%. I enabled `jpg_ram` for `d45` and added flushed log lines (`T-START` through `T-DONE`) in `A/MFILM/MFILM.LOG`.

## 3. 12-bit uncompressed `.DNG` reader
SX20 IS has no native `.CR2`. I wrote `src/mfilm_dng.h` and `src/mfilm_dng.c` to unpack CHDK 12-bit `.DNG` (`4008x3012` active `RGGB`) with `SX20_MATRIX_Q12`.

## 4. 4:3 `S/M/L` at Q95 and 3 MB `L` buffer
I changed output sizes to `S (800x600, 512 KB)`, `M (1280x960, 1536 KB)`, and `L (1920x1440, 3072 KB)` using Q95 (4:4:4) tables. Raising `MF_JPG_RAM_L` from `2048 KB` to `3072 KB` stopped `E-MEM` when LUT-processed `L` frames exceeded 2 MB (`peak_ram = 381,029 B`).

## 5. 3D LUT verification
`chdk/mfilm_mod.c` reads from `A/MFILM/LUT` (singular). I installed `LOOK00.LUT` through `LOOK07.LUT` (`107,819 B` each) from `mfilm-0.2.5-tables.zip` and verified `LOOK03.LUT` on `MF_1806L.jpg` (`HSV-sat +62%`, `p99 248.6 -> 208.8`).

## 6. Exif 2.21 and DCIM copy
I added a 144-byte `APP1 Exif 2.21` header in `jpg_start()` and copied each developed print to `A/DCIM/<folder>/MFx_rrff.JPG` for Canon PLAY.

## 7. Initial VRAM `View print` (`sx20-pro-v1`)
I tested DIGIC 4 `UYVYYY` packing (`720x224`, `1,080 B/row`) in `tools/sim_sx20_viewprint.c` (`MAE = 0.74/255`, `PSNR = 45.14 dB`) and deployed the first `View print` build.

## 8. Auto-detect `360x240` `View print` and `BmpDDev.c` fix (`sx20-pro-v2`)
Hardware testing on `IMG_4025.DNG` and `IMG_4026.DNG` exposed three bugs in `v1`:
1. `enter_size()` set `w_prev_src_h` before the user picked `M` or `L`, leaving it stuck at `600`. On `Size L (1440)`, `preview_band_cb()` stretched the top 41.6% vertically by `2.4x` and cut off the bottom 58.4%. I moved allocation into `start_develop()` and derived `src_h` from `width` inside `preview_band_cb()`.
2. `PV_H = 224` left a 16-pixel strip of stale Canon PLAY pixels at the bottom. I raised `PV_H` to `240` (`360x240`, `168.75 KB` `UYVY`), added a stack-only TIFF `0x0112` orientation reader (`204x240` centered for portrait `6/8`), and dropped `vp_off` when writing to `fb + py * vp_bw`.
3. `ROMLOG.LOG` recorded `ASSERT!! BmpDDev.c Line 232` in `SpyTask`. I gated `vid_bitmap_refresh()` with `w_vp_refreshed` so it runs once per `MF_SCR_VIEW` entry.

Retesting on the SX20 IS passed with no distortion, no crop, and no errors.
