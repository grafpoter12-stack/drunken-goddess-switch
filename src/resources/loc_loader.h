#ifndef DGS_LOC_LOADER_H
#define DGS_LOC_LOADER_H

#include "../core/types.h"
#include <stdbool.h>

typedef struct {
    char *key;
    char *val;
} DgsLocEntry;

typedef struct {
    DgsLocEntry *entries;
    int count;
    char *arena;
} DgsLocTable;

#define DGS_LANG_COUNT 2

typedef struct {
    DgsLocTable tables[DGS_LANG_COUNT];
} DgsLocBank;

void dgs_loc_init(DgsLocBank *bank);
bool dgs_loc_load_tsv(DgsLocBank *bank, Language lang, const char *path);
void dgs_loc_free(DgsLocBank *bank);

const char *dgs_loc_get(const DgsLocBank *bank, Language lang, const char *key, const char *fallback);

#endif
