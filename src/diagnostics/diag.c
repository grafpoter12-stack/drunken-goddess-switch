#include "diag.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void dgs_diag_init(DgsDiag *d) {
    memset(d, 0, sizeof(*d));
}

void dgs_diag_log(DgsDiag *d, const char *fmt, ...) {
    char *slot = d->lines[d->head];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(slot, DGS_LOG_LEN, fmt, ap);
    va_end(ap);
    slot[DGS_LOG_LEN - 1] = '\0';
    d->head = (d->head + 1) % DGS_LOG_CAP;
    if (d->count < DGS_LOG_CAP) d->count++;
}

void dgs_diag_record_frame(DgsDiag *d, float dt_sec) {
    d->frame_count++;
    d->frame_ms_last = dt_sec * 1000.0f;
    if (dt_sec > 0.0001f) {
        float inst_fps = 1.0f / dt_sec;
        if (d->fps_avg <= 0.1f) d->fps_avg = inst_fps;
        else d->fps_avg = d->fps_avg * 0.92f + inst_fps * 0.08f;
    }
}

const char *dgs_diag_get_line(const DgsDiag *d, int oldest_index) {
    if (oldest_index < 0 || oldest_index >= d->count) return "";
    int start = (d->head - d->count + DGS_LOG_CAP) % DGS_LOG_CAP;
    int idx = (start + oldest_index) % DGS_LOG_CAP;
    return d->lines[idx];
}
