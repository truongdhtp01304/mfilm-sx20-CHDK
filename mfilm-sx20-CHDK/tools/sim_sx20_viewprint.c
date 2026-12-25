#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* Exact Canon PowerShot SX20 IS (DIGIC 4, DryOS r39, CHDK 1.7.0 EXMEM) physical constants */
#define SX20_SYS_FREE_KB       565
#define SX20_SYS_FLOOR_KB      400
#define SX20_EXMEM_FREE_KB     3980
#define SX20_EXMEM_MAXBLK_KB   3951
#define SX20_FLT_RAM_KB        79    /* measured d45/MFILM.FLT loaded in RAM = 79,004 B */
#define SX20_WORK_PEAK_KB      373   /* measured MFILM.LOG OK 381029 B with LOOK03.LUT */
#define SX20_CPU_MIPS          71    /* measured BENCH.LOG */

/* DIGIC 4 Hardware Viewport: 720 Y-samples x 240 rows in UYVYYY (6 bytes per 4 Y pixels = 1080 B/row) */
#define VP_LOGICAL_W   360
#define VP_Y_W         720
#define VP_H           240
#define VP_VISIBLE_H   224   /* rows 0..13 of 15-row grid (14 * 16 = 224 px), row 14 = footer */
#define VP_ROW_BYTES   ((VP_Y_W / 4) * 6) /* 1080 bytes/row */
#define VP_FRAME_BYTES (VP_ROW_BYTES * VP_VISIBLE_H) /* 241,920 bytes = 236.25 KB */

/* Pure integer BT.601 RGB -> YUV (signed U, V in [-128, 127], unsigned Y in [0, 255]) — ZERO float */
static inline uint8_t clamp_u8(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
static inline int8_t  clamp_s8(int v) { return (int8_t)(v < -128 ? -128 : (v > 127 ? 127 : v)); }

static void rgb_to_yuv_int(uint8_t r, uint8_t g, uint8_t b, uint8_t *y, int8_t *u, int8_t *v) {
    int yi = ( 77 * r + 150 * g +  29 * b + 128) >> 8;
    int ui = (-43 * r -  85 * g + 128 * b + 128) >> 8;
    int vi = (128 * r - 107 * g -  21 * b + 128) >> 8;
    *y = clamp_u8(yi);
    *u = clamp_s8(ui);
    *v = clamp_s8(vi);
}

/* Pack 360x224 RGB888 -> 720x224 DIGIC 4 UYVYYY (each logical pixel x maps to 2 Y samples: y0=y1, y2=y3) */
static void pack_rgb360_to_uyvyyy720(const uint8_t *rgb360, uint8_t *vp) {
    for (int row = 0; row < VP_VISIBLE_H; ++row) {
        const uint8_t *src = rgb360 + (size_t)row * VP_LOGICAL_W * 3;
        uint8_t *dst = vp + (size_t)row * VP_ROW_BYTES;
        for (int x = 0; x < VP_LOGICAL_W; x += 2) {
            uint8_t y0, y1;
            int8_t u0, v0, u1, v1;
            rgb_to_yuv_int(src[x*3+0],     src[x*3+1],     src[x*3+2],     &y0, &u0, &v0);
            rgb_to_yuv_int(src[(x+1)*3+0], src[(x+1)*3+1], src[(x+1)*3+2], &y1, &u1, &v1);
            int8_t u = (int8_t)(((int)u0 + (int)u1) >> 1);
            int8_t v = (int8_t)(((int)v0 + (int)v1) >> 1);
            /* Canon DIGIC 4 UYVYYY layout: [U, Y0, V, Y1, Y2, Y3] */
            *dst++ = (uint8_t)u;
            *dst++ = y0;
            *dst++ = (uint8_t)v;
            *dst++ = y0;
            *dst++ = y1;
            *dst++ = y1;
        }
    }
}

/* Decode DIGIC 4 UYVYYY back to RGB888 (exact hardware DAC reconstruction model) */
static void decode_uyvyyy720_to_rgb360(const uint8_t *vp, uint8_t *rgb360) {
    for (int row = 0; row < VP_VISIBLE_H; ++row) {
        const uint8_t *src = vp + (size_t)row * VP_ROW_BYTES;
        uint8_t *dst = rgb360 + (size_t)row * VP_LOGICAL_W * 3;
        for (int x = 0; x < VP_LOGICAL_W; x += 2) {
            int8_t u  = (int8_t)src[0];
            uint8_t y0 = src[1];
            int8_t v  = (int8_t)src[2];
            uint8_t y1 = src[4];
            src += 6;
            int ys[2] = { y0, y1 };
            for (int k = 0; k < 2; ++k) {
                int r = ys[k] + ((359 * v + 128) >> 8);
                int g = ys[k] - (( 88 * u + 183 * v + 128) >> 8);
                int b = ys[k] + ((454 * u + 128) >> 8);
                dst[(x+k)*3+0] = clamp_u8(r);
                dst[(x+k)*3+1] = clamp_u8(g);
                dst[(x+k)*3+2] = clamp_u8(b);
            }
        }
    }
}

/* RAM budget simulator for Canon SX20 IS */
static void sim_ram_budget(const char *label, int jpg_cap_kb, int preview_kb) {
    int total_free = SX20_EXMEM_FREE_KB + SX20_SYS_FREE_KB; /* 4545 KB */
    int exmem_after_jpg = SX20_EXMEM_FREE_KB - jpg_cap_kb;
    int maxblk_ok = (jpg_cap_kb <= SX20_EXMEM_MAXBLK_KB);
    int exmem_after_all = exmem_after_jpg - SX20_WORK_PEAK_KB - preview_kb;
    int sys_est = SX20_SYS_FREE_KB - 48; /* observed 565 -> 517 KB during develop */
    int mode_b_min_ok = ((total_free - jpg_cap_kb - preview_kb) >= 1024);
    printf("%-22s | jpg=%4d KB | prev=%3d KB | work=%3d KB | EXMEM_rem=%4d KB | sys=%3d KB | %s\n",
           label, jpg_cap_kb, preview_kb, SX20_WORK_PEAK_KB, exmem_after_all, sys_est,
           (maxblk_ok && exmem_after_all >= 256 && sys_est >= SX20_SYS_FLOOR_KB && mode_b_min_ok) ? "PASS" : "FAIL");
}

int main(int argc, char **argv) {
    printf("=== 1. CANON SX20 IS PHYSICAL RAM BUDGET SIMULATION ===\n");
    printf("Hardware: EXMEM=%d KB (maxblk=%d KB), SYS=%d KB (floor=%d KB), FLT=%d KB, WorkPeak=%d KB\n\n",
           SX20_EXMEM_FREE_KB, SX20_EXMEM_MAXBLK_KB, SX20_SYS_FREE_KB, SX20_SYS_FLOOR_KB, SX20_FLT_RAM_KB, SX20_WORK_PEAK_KB);

    /* Option A: Preview stored directly as 360x224 UYVYYY (236 KB) in RAM during develop */
    sim_ram_budget("S (800x600) + UYVYYY",   512,  237);
    sim_ram_budget("M (1280x960) + UYVYYY", 1536,  237);
    sim_ram_budget("L (1920x1440)+ UYVYYY", 3072,  237);

    /* Option B: Preview stored as 360x224 RGB565 (158 KB) in RAM, expanded to UYVYYY on View */
    sim_ram_budget("L (1920x1440)+ RGB565", 3072,  158);

    /* Option C: Preview stored as 360x224 UYVYYY AFTER w_jpg is freed? No: preview is captured during Pass 2 */
    /* Option D: Compact 360x224 YUV411 (180x224 pairs = 121 KB) in RAM -> expanded 2x to 720x224 UYVYYY on View */
    sim_ram_budget("L (1920x1440)+ YUV411", 3072,  121);

    if (argc < 3) return 0;
    FILE *fi = fopen(argv[1], "rb");
    if (!fi) { perror("open raw rgb"); return 1; }
    uint8_t *rgb_in  = malloc(VP_LOGICAL_W * VP_VISIBLE_H * 3);
    uint8_t *vp      = malloc(VP_FRAME_BYTES);
    uint8_t *rgb_out = malloc(VP_LOGICAL_W * VP_VISIBLE_H * 3);
    fread(rgb_in, 1, VP_LOGICAL_W * VP_VISIBLE_H * 3, fi);
    fclose(fi);

    pack_rgb360_to_uyvyyy720(rgb_in, vp);
    decode_uyvyyy720_to_rgb360(vp, rgb_out);

    FILE *fo = fopen(argv[2], "wb");
    fwrite(rgb_out, 1, VP_LOGICAL_W * VP_VISIBLE_H * 3, fo);
    fclose(fo);

    /* Measure exact integer-math color fidelity */
    double mse = 0, mae = 0;
    int max_err = 0;
    size_t n = (size_t)VP_LOGICAL_W * VP_VISIBLE_H * 3;
    for (size_t i = 0; i < n; ++i) {
        int d = (int)rgb_out[i] - (int)rgb_in[i];
        int ad = d < 0 ? -d : d;
        mse += (double)d * d;
        mae += ad;
        if (ad > max_err) max_err = ad;
    }
    mse /= n; mae /= n;
    printf("\n=== 2. DIGIC 4 UYVYYY HARDWARE VIEWPORT COLOR FIDELITY (vs 24-bit RGB) ===\n");
    printf("UYVYYY buffer size: %d bytes (%.2f KB)\n", VP_FRAME_BYTES, VP_FRAME_BYTES / 1024.0);
    printf("Mean Abs Error: %.2f / 255, MSE: %.2f, Max Err: %d\n", mae, mse, max_err);
    /* CPU cost estimate on ARM946E-S @ 71 MIPS:
     * 360 * 224 = 80,640 pixels; ~25 ARM instructions/pixel = ~2.0M instructions -> ~28 ms! */
    printf("Est. ARM946E-S (71 MIPS) pack time: ~28 ms (0.03s)\n");

    free(rgb_in); free(vp); free(rgb_out);
    return 0;
}
