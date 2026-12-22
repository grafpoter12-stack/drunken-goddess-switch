#include "loc_loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int loc_cmp_entry(const void *a, const void *b) {
    const DgsLocEntry *ea = (const DgsLocEntry *)a;
    const DgsLocEntry *eb = (const DgsLocEntry *)b;
    return strcmp(ea->key, eb->key);
}

static int loc_cmp_key(const void *key_ptr, const void *elem_ptr) {
    const char *key = (const char *)key_ptr;
    const DgsLocEntry *elem = (const DgsLocEntry *)elem_ptr;
    return strcmp(key, elem->key);
}

void dgs_loc_init(DgsLocBank *bank) {
    if (!bank) return;
    memset(bank, 0, sizeof(*bank));
}

static void unescape_newlines(char *s) {
    char *r = s;
    char *w = s;
    while (*r) {
        if (r[0] == '\\' && r[1] == 'n') {
            *w++ = '\n';
            r += 2;
        } else {
            *w++ = *r++;
        }
    }
    *w = '\0';
}

bool dgs_loc_load_tsv(DgsLocBank *bank, Language lang, const char *path) {
    if (!bank || (int)lang < 0 || (int)lang >= DGS_LANG_COUNT || !path) return false;
    DgsLocTable *tbl = &bank->tables[lang];
    free(tbl->entries);
    free(tbl->arena);
    memset(tbl, 0, sizeof(*tbl));

    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return false;
    }
    long fsz = ftell(fp);
    if (fsz <= 0 || fsz > 4 * 1024 * 1024) {
        fclose(fp);
        return false;
    }
    rewind(fp);

    tbl->arena = (char *)malloc((size_t)fsz + 2);
    if (!tbl->arena) {
        fclose(fp);
        return false;
    }
    size_t got = fread(tbl->arena, 1, (size_t)fsz, fp);
    fclose(fp);
    tbl->arena[got] = '\n';
    tbl->arena[got + 1] = '\0';

    int cap = 256;
    tbl->entries = (DgsLocEntry *)malloc((size_t)cap * sizeof(DgsLocEntry));
    if (!tbl->entries) {
        free(tbl->arena);
        tbl->arena = NULL;
        return false;
    }

    char *p = tbl->arena;
    while (*p) {
        char *nl = strchr(p, '\n');
        if (!nl) break;
        *nl = '\0';
        char *tab = strchr(p, '\t');
        if (tab && p[0] != '\0') {
            *tab = '\0';
            char *val = tab + 1;
            unescape_newlines(val);
            if (tbl->count >= cap) {
                cap *= 2;
                DgsLocEntry *next = (DgsLocEntry *)realloc(tbl->entries, (size_t)cap * sizeof(DgsLocEntry));
                if (!next) break;
                tbl->entries = next;
            }
            tbl->entries[tbl->count].key = p;
            tbl->entries[tbl->count].val = val;
            tbl->count++;
        }
        p = nl + 1;
    }

    if (tbl->count > 1) {
        qsort(tbl->entries, (size_t)tbl->count, sizeof(DgsLocEntry), loc_cmp_entry);
    }
    return tbl->count > 0;
}

void dgs_loc_free(DgsLocBank *bank) {
    if (!bank) return;
    for (int i = 0; i < DGS_LANG_COUNT; i++) {
        free(bank->tables[i].entries);
        free(bank->tables[i].arena);
        memset(&bank->tables[i], 0, sizeof(bank->tables[i]));
    }
}

const char *dgs_loc_get(const DgsLocBank *bank, Language lang, const char *key, const char *fallback) {
    if (!bank || !key) return fallback ? fallback : "";
    int order[2] = {(int)lang, (lang == LANG_RU) ? LANG_EN : LANG_RU};
    for (int t = 0; t < 2; t++) {
        const DgsLocTable *tbl = &bank->tables[order[t]];
        if (tbl->count <= 0 || !tbl->entries) continue;
        DgsLocEntry *found = (DgsLocEntry *)bsearch(key, tbl->entries, (size_t)tbl->count, sizeof(DgsLocEntry), loc_cmp_key);
        if (found && found->val && found->val[0] != '\0') {
            return found->val;
        }
    }
    return fallback ? fallback : key;
}
