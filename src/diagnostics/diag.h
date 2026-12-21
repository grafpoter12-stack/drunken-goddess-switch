#ifndef DGS_DIAG_H
#define DGS_DIAG_H

#include <stdint.h>

#define DGS_LOG_CAP 32
#define DGS_LOG_LEN 96

typedef struct {
    char lines[DGS_LOG_CAP][DGS_LOG_LEN];
    int head;
    int count;
    float fps_avg;
    float frame_ms_last;
    uint32_t frame_count;
} DgsDiag;

void dgs_diag_init(DgsDiag *d);
void dgs_diag_log(DgsDiag *d, const char *fmt, ...);
void dgs_diag_record_frame(DgsDiag *d, float dt_sec);
const char *dgs_diag_get_line(const DgsDiag *d, int oldest_index);

#endif
