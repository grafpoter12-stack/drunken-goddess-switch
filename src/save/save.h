#ifndef DGS_SAVE_H
#define DGS_SAVE_H

#include "../core/types.h"
#include <stdbool.h>

#define DGS_SAVE_MAGIC 0x31534744u /* "DGS1" */
#define DGS_SAVE_VERSION 1u

typedef enum {
    SAVE_LOAD_OK = 0,
    SAVE_LOAD_RECOVERED_BACKUP,
    SAVE_LOAD_DEFAULT_NEW,
    SAVE_LOAD_CORRUPT_RESET
} SaveLoadResult;

void dgs_save_defaults(GameSaveData *out);
uint32_t dgs_save_compute_crc(const GameSaveData *s);
bool dgs_save_validate(const GameSaveData *s);
bool dgs_save_write_atomic(const char *path, const GameSaveData *s);
SaveLoadResult dgs_save_load(const char *path, GameSaveData *out);
bool dgs_save_delete(const char *path);

#endif
