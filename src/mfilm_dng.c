#include "mfilm_dng.h"

#include <stdio.h>
#include <string.h>

/* Canon PowerShot SX20 IS: Camera RGB -> linear sRGB (Q12), derived from CHDK CAM_COLORMATRIX1 */
static const int SX20_MATRIX_Q12[3][3] = {
    {  5736, -1815,   174 },
    { -1643,  7086, -1347 },
    {    40, -1826,  5882 }
};

struct mf_dng_reader {
    FILE *fp;
    uint8_t *line_buf;
    uint32_t strip_off;
    uint32_t row_bytes;
    int raw_w;
    int crop_l, crop_t, crop_w, crop_h;
    int cur_y;
};

static uint16_t rd16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static char up_ch(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

int mf_dng_is_path(const char *path) {
    if (!path) return 0;
    size_t n = strlen(path);
    if (n < 4) return 0;
    return path[n - 4] == '.' &&
           up_ch(path[n - 3]) == 'D' &&
           up_ch(path[n - 2]) == 'N' &&
           up_ch(path[n - 1]) == 'G';
}

static int str_has_sx20(const char *s) {
    for (size_t i = 0; s[i] && s[i + 1] && s[i + 2] && s[i + 3]; ++i) {
        if (up_ch(s[i]) == 'S' && up_ch(s[i + 1]) == 'X' &&
            s[i + 2] == '2' && s[i + 3] == '0') return 1;
    }
    return 0;
}

static uint32_t entry_u32(uint16_t type, const uint8_t *val) {
    if (type == 3) return rd16(val);
    if (type == 4) return rd32(val);
    if (type == 1) return val[0];
    return 0;
}

static int read_at(FILE *fp, uint32_t off, void *buf, size_t n) {
    if (fseek(fp, (long)off, SEEK_SET) != 0) return 0;
    return fread(buf, 1, n, fp) == n;
}

static void parse_ifd(FILE *fp, uint32_t ifd_off, mf_dng_info_t *info,
                      uint32_t *subifd_out, int *compression_out, int is_sub) {
    uint8_t cnt_b[2];
    if (!read_at(fp, ifd_off, cnt_b, 2)) return;
    uint16_t n = rd16(cnt_b);
    if (n > 256) n = 256;

    for (uint16_t i = 0; i < n; ++i) {
        uint8_t e[12];
        if (!read_at(fp, ifd_off + 2u + (uint32_t)i * 12u, e, 12)) break;
        uint16_t tag = rd16(e);
        uint16_t type = rd16(e + 2);
        uint32_t count = rd32(e + 4);
        uint32_t val_off = rd32(e + 8);

        if (tag == 0x0110 && type == 2 && count > 0 && !info->model[0]) {
            size_t len = (count < MF_DNG_MODEL_LEN - 1) ? (size_t)count : (size_t)(MF_DNG_MODEL_LEN - 1);
            if (count <= 4) memcpy(info->model, e + 8, len);
            else read_at(fp, val_off, info->model, len);
            info->model[len] = '\0';
        } else if (tag == 0x014A && !is_sub && subifd_out && count >= 1) {
            if (count == 1) *subifd_out = val_off;
            else {
                uint8_t b[4];
                if (read_at(fp, val_off, b, 4)) *subifd_out = rd32(b);
            }
        } else if (tag == 0x0100) {
            int w = (int)entry_u32(type, e + 8);
            if (is_sub || info->raw_w == 0) info->raw_w = w;
        } else if (tag == 0x0101) {
            int h = (int)entry_u32(type, e + 8);
            if (is_sub || info->raw_h == 0) info->raw_h = h;
        } else if (tag == 0x0102 && count == 1) {
            int b = (int)entry_u32(type, e + 8);
            if (is_sub || info->bits == 0) info->bits = b;
        } else if (tag == 0x0103 && compression_out) {
            *compression_out = (int)entry_u32(type, e + 8);
        } else if (tag == 0x0111 && count >= 1) {
            uint32_t so = (count == 1) ? entry_u32(type, e + 8) : 0;
            if (count > 1) {
                uint8_t b[4];
                if (read_at(fp, val_off, b, 4)) so = (type == 3) ? rd16(b) : rd32(b);
            }
            if (is_sub || info->strip_off == 0) info->strip_off = so;
        } else if (tag == 0xC61A && count >= 1) {
            if (type == 3 || type == 4) {
                if (count == 1) info->black = (int)entry_u32(type, e + 8);
                else {
                    uint8_t b[4];
                    if (read_at(fp, val_off, b, (type == 3) ? 2 : 4))
                        info->black = (int)((type == 3) ? rd16(b) : rd32(b));
                }
            } else if (type == 5) {
                uint8_t b[8];
                if (read_at(fp, val_off, b, 8)) {
                    uint32_t num = rd32(b), den = rd32(b + 4);
                    if (den > 0) info->black = (int)(num / den);
                }
            }
        } else if (tag == 0xC61D && count >= 1) {
            info->white = (int)entry_u32(type, e + 8);
        } else if (tag == 0xC68D && count == 4 && type == 4) {
            uint8_t b[16];
            if (read_at(fp, val_off, b, 16)) {
                int y1 = (int)rd32(b);
                int x1 = (int)rd32(b + 4);
                int y2 = (int)rd32(b + 8);
                int x2 = (int)rd32(b + 12);
                info->crop_l = (x1 + 1) & ~1;
                info->crop_t = (y1 + 1) & ~1;
                info->crop_w = (x2 - info->crop_l) & ~1;
                info->crop_h = (y2 - info->crop_t) & ~1;
            }
        } else if (tag == 0xC628 && count == 3 && type == 5) {
            uint8_t b[24];
            if (read_at(fp, val_off, b, 24)) {
                uint32_t inv[3] = { 4096u, 4096u, 4096u };
                int ok = 1;
                for (int c = 0; c < 3; ++c) {
                    uint32_t num = rd32(b + c * 8);
                    uint32_t den = rd32(b + c * 8 + 4);
                    if (num == 0 || den == 0) { ok = 0; break; }
                    while (num > 32767u || den > 32767u) { num >>= 1; den >>= 1; }
                    if (num == 0) num = 1;
                    inv[c] = (den * 4096u) / num;
                }
                if (ok && inv[1] > 0) {
                    for (int c = 0; c < 3; ++c) {
                        uint32_t v = inv[c];
                        if (v > 65535u) v = 65535u;
                        info->wb_q12[c] = (int)((v * 4096u) / inv[1]);
                    }
                }
            }
        }
    }
}

mf_err_t mf_dng_probe(const char *path, mf_dng_info_t *info) {
    if (!path || !info) return MF_ERR_RAW;
    memset(info, 0, sizeof(*info));

    FILE *fp = fopen(path, "rb");
    if (!fp) return MF_ERR_NOCR2;

    uint8_t hdr[8];
    if (fread(hdr, 1, 8, fp) != 8 || hdr[0] != 'I' || hdr[1] != 'I' || rd16(hdr + 2) != 42) {
        fclose(fp);
        return MF_ERR_RAW;
    }

    uint32_t ifd0 = rd32(hdr + 4);
    uint32_t subifd = 0;
    int comp = 1;
    parse_ifd(fp, ifd0, info, &subifd, &comp, 0);
    if (subifd != 0) {
        parse_ifd(fp, subifd, info, NULL, &comp, 1);
    }
    fclose(fp);

    if (comp != 1 || info->bits != 12 || info->raw_w <= 0 || info->raw_h <= 0 ||
        (info->raw_w & 1) != 0 || info->raw_w > 8192 || info->strip_off == 0) {
        return MF_ERR_RAW;
    }

    if (info->crop_w <= 0 || info->crop_h <= 0) {
        info->crop_l = 0;
        info->crop_t = 0;
        info->crop_w = info->raw_w & ~1;
        info->crop_h = info->raw_h & ~1;
    }
    if (info->white <= 0) info->white = 4095;
    if (info->black <= 0) info->black = 128;
    info->row_bytes = ((uint32_t)info->raw_w * 3u) / 2u;
    info->cfa = (mf_cfa_t)0; /* RGGB */

    if (info->wb_q12[1] <= 0) {
        info->wb_q12[0] = 4096;
        info->wb_q12[1] = 4096;
        info->wb_q12[2] = 4096;
    }

    if (str_has_sx20(info->model) || (info->raw_w == 4080 && info->raw_h == 3048)) {
        memcpy(info->matrix_q12, SX20_MATRIX_Q12, sizeof(SX20_MATRIX_Q12));
        info->known_camera = 1;
    } else {
        info->matrix_q12[0][0] = 4096;
        info->matrix_q12[1][1] = 4096;
        info->matrix_q12[2][2] = 4096;
        info->known_camera = 0;
    }
    return MF_ERR_NONE;
}

static int dng_read_row(void *ctx, int y, uint16_t *row_buf) {
    mf_dng_reader_t *r = (mf_dng_reader_t *)ctx;
    if (!r || !r->fp || y < 0 || y >= r->crop_h) return 0;

    int sy = r->crop_t + y;
    if (r->cur_y != sy) {
        uint32_t off = r->strip_off + (uint32_t)sy * r->row_bytes;
        if (fseek(r->fp, (long)off, SEEK_SET) != 0) return 0;
        r->cur_y = sy;
    }
    if (fread(r->line_buf, 1, r->row_bytes, r->fp) != r->row_bytes) return 0;
    r->cur_y = sy + 1;

    /* Unpack 12-bit big-endian TIFF/DNG pairs (2 pixels per 3 bytes) */
    int x0 = r->crop_l;
    const uint8_t *p = r->line_buf + (x0 / 2) * 3;
    for (int i = 0; i < r->crop_w; i += 2, p += 3) {
        row_buf[i]     = (uint16_t)(((uint16_t)p[0] << 4) | (p[1] >> 4));
        row_buf[i + 1] = (uint16_t)(((uint16_t)(p[1] & 0x0Fu) << 8) | p[2]);
    }
    return 1;
}

static int dng_rewind(void *ctx) {
    mf_dng_reader_t *r = (mf_dng_reader_t *)ctx;
    if (!r) return 0;
    r->cur_y = -1;
    return 1;
}

mf_err_t mf_dng_reader_open(mf_dng_reader_t **out, const char *path,
                            const mf_dng_info_t *info, mf_mem_tracker_t *tr) {
    if (!out || !path || !info) return MF_ERR_RAW;
    *out = NULL;

    mf_dng_reader_t *r = (mf_dng_reader_t *)mf_mem_alloc(tr, sizeof(*r));
    if (!r) return MF_ERR_MEM;
    memset(r, 0, sizeof(*r));

    r->line_buf = (uint8_t *)mf_mem_alloc(tr, info->row_bytes);
    if (!r->line_buf) {
        mf_mem_free(tr, r, sizeof(*r));
        return MF_ERR_MEM;
    }
    r->fp = fopen(path, "rb");
    if (!r->fp) {
        mf_mem_free(tr, r->line_buf, r->row_bytes ? r->row_bytes : info->row_bytes);
        mf_mem_free(tr, r, sizeof(*r));
        return MF_ERR_NOCR2;
    }

    r->strip_off = info->strip_off;
    r->row_bytes = info->row_bytes;
    r->raw_w = info->raw_w;
    r->crop_l = info->crop_l;
    r->crop_t = info->crop_t;
    r->crop_w = info->crop_w;
    r->crop_h = info->crop_h;
    r->cur_y = -1;
    *out = r;
    return MF_ERR_NONE;
}

void mf_dng_reader_close(mf_dng_reader_t *r, mf_mem_tracker_t *tr) {
    if (!r) return;
    if (r->fp) fclose(r->fp);
    if (r->line_buf) mf_mem_free(tr, r->line_buf, r->row_bytes);
    mf_mem_free(tr, r, sizeof(*r));
}

void mf_dng_bind_source(mf_raw_source_t *src, mf_dng_reader_t *r, const mf_dng_info_t *info) {
    memset(src, 0, sizeof(*src));
    src->width = info->crop_w;
    src->height = info->crop_h;
    src->bits = info->bits;
    src->black = info->black;
    src->white = info->white;
    src->cfa = info->cfa;
    memcpy(src->wb_q12, info->wb_q12, sizeof(src->wb_q12));
    memcpy(src->matrix_q12, info->matrix_q12, sizeof(src->matrix_q12));
    src->ctx = r;
    src->read_row = dng_read_row;
    src->rewind = dng_rewind;
}
