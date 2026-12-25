#ifndef MFILM_DNG_H
#define MFILM_DNG_H

#include "mfilm_config.h"
#include "mfilm_mem.h"
#include "mfilm_raw.h"

#define MF_DNG_MODEL_LEN 40

typedef struct {
    char model[MF_DNG_MODEL_LEN];
    int known_camera;
    int raw_w, raw_h;
    int crop_l, crop_t, crop_w, crop_h;
    int bits;
    int black, white;
    mf_cfa_t cfa;
    int wb_q12[3];
    int matrix_q12[3][3];
    uint32_t strip_off;
    uint32_t row_bytes;
} mf_dng_info_t;

typedef struct mf_dng_reader mf_dng_reader_t;

int mf_dng_is_path(const char *path);
mf_err_t mf_dng_probe(const char *path, mf_dng_info_t *info);
mf_err_t mf_dng_reader_open(mf_dng_reader_t **out, const char *path,
                            const mf_dng_info_t *info, mf_mem_tracker_t *tr);
void mf_dng_reader_close(mf_dng_reader_t *r, mf_mem_tracker_t *tr);
void mf_dng_bind_source(mf_raw_source_t *src, mf_dng_reader_t *r, const mf_dng_info_t *info);

#endif /* MFILM_DNG_H */
