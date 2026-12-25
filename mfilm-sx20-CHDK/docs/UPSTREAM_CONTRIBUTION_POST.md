# Upstream GitHub Issue / PR Draft

Note: Tagging `@HNGSeries` in a standalone repo `README.md` does not trigger a GitHub notification. Fork `https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK`, push your `sx20-pro` branch to that fork, and open an Issue or Draft PR on the upstream repo using the text below.

### Title
`[Hardware Test & Port] Canon PowerShot SX20 IS (GM1.02D, DIGIC 4): DNG 12-bit, DryOS jpg_ram fix, S/M/L Q95, Exif 2.21, DCIM copy & 360x240 UYVYYY View print`

### Body
Hi @HNGSeries,

I ported and tested `mfilm-canon-film-simulation-CHDK` on a physical Canon PowerShot SX20 IS (`GM1.02D`, DIGIC 4, DryOS r39, 12.1 MP CCD) running CHDK `1.7.0 r6358` (`OPT_EXMEM_MALLOC=1`). End-to-end development and `View print` run on the camera without errors.

#### Hardware and memory
- Camera: PowerShot SX20 IS `102d`, ARM946E-S (`71 MIPS`)
- CHDK `1.7.0 r6358` (`OPT_EXMEM_MALLOC=1`): `mem_system = 561-565 KB` (`499-517 KB` during develop), `mem_exmem = 3,980 KB` (`maxblk 3,951 KB`)
- Toolchain: `gcc-arm-none-eabi-10.3-2021.10` (`-mfloat-abi=soft -mgeneral-regs-only`, CHDK 1.7.0 exports only)

#### Changes in branch `sx20-pro` (tag `sx20-pro-v2`)
1. **DryOS Step-4 crash**: Enabling `jpg_ram` on `d45` stopped the camera shutdown at 90% caused by DryOS `rename()`.
2. **CHDK `.DNG` input (`src/mfilm_dng.c/.h`)**: Added a 12-bit uncompressed DNG reader (`4008x3012` active `RGGB`) with `SX20_MATRIX_Q12` for PowerShots without native `.CR2`.
3. **4:3 `S/M/L` Q95 + 3 MB `L` cap**: `S (800x600, 512 KB)`, `M (1280x960, 1536 KB)`, `L (1920x1440, 3072 KB)`. With `LOOK03.LUT`, `L` Q95 (4:4:4) files hit ~2.5 MB and triggered `E-MEM` under a 2 MB cap; bumping to 3 MB fixed it (~40 s per `L` frame, steady `1,394-1,401 KB` free RAM across 8 runs).
4. **Exif 2.21 + DCIM copy**: Wrote a 144-byte `APP1` Exif block in `jpg_start()` and copied prints to `A/DCIM/<folder>/MFx_rrff.JPG` for Canon PLAY.
5. **DIGIC 4 `UYVYYY` `View print` (`chdk/mfilm_mod.c`)**: Captures `360x240` `UYVY` (`168.75 KB`) from `band_cb`, derives `src_h` from `width`, reads TIFF `0x0112` orientation from the `.DNG` header on the stack (rotates portrait to `204x240` centered with black bars), writes from `fb + py * vp_bw`, and calls `vid_bitmap_refresh()` once per screen entry to avoid `ASSERT!! BmpDDev.c Line 232`. Includes host simulator `tools/sim_sx20_viewprint.c`.

#### Code
- Fork branch `sx20-pro` / tag `sx20-pro-v2`: `https://github.com/truongdhtp01304/mfilm-sx20-CHDK`

@HNGSeries, let me know which parts you want as separate PRs (the DryOS `jpg_ram` fix, the DNG reader, or the DIGIC 4 `View print`). I can split them to match your repo style and test on the SX20 IS.
