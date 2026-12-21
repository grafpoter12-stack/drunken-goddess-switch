#include "save.h"
#include "../core/crc32.h"
#include <stdio.h>
#include <string.h>

void dgs_save_defaults(GameSaveData *out) {
    memset(out, 0, sizeof(*out));
    out->magic = DGS_SAVE_MAGIC;
    out->version = DGS_SAVE_VERSION;
    out->settings.bgm_volume = 65;
    out->settings.sfx_volume = 80;
    out->settings.muted = false;
    out->settings.language = LANG_RU;
    out->player_level = 1;
    out->coins = 20;
    out->story_level = 1;
    out->crc32 = dgs_save_compute_crc(out);
}

uint32_t dgs_save_compute_crc(const GameSaveData *s) {
    GameSaveData copy = *s;
    copy.crc32 = 0;
    return dgs_crc32(&copy, sizeof(copy));
}

bool dgs_save_validate(const GameSaveData *s) {
    if (!s) return false;
    if (s->magic != DGS_SAVE_MAGIC) return false;
    if (s->version != DGS_SAVE_VERSION) return false;
    if (s->player_level < 1 || s->player_level > DGS_MAX_PLAYER_LEVEL) return false;
    if (s->story_level < 1 || s->story_level > DGS_MAX_STORY_LEVEL) return false;
    if (s->settings.bgm_volume < 0 || s->settings.bgm_volume > 100) return false;
    if (s->settings.sfx_volume < 0 || s->settings.sfx_volume > 100) return false;
    if (s->settings.language != LANG_RU && s->settings.language != LANG_EN) return false;
    return dgs_save_compute_crc(s) == s->crc32;
}

static bool write_file_exact(const char *path, const void *buf, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    size_t written = fwrite(buf, 1, len, f);
    int flush_ok = fflush(f);
    int close_ok = fclose(f);
    return written == len && flush_ok == 0 && close_ok == 0;
}

static bool read_file_exact(const char *path, GameSaveData *out) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    size_t n = fread(out, 1, sizeof(*out), f);
    int extra = fgetc(f);
    fclose(f);
    return n == sizeof(*out) && extra == EOF;
}

bool dgs_save_write_atomic(const char *path, const GameSaveData *s) {
    if (!path || !s) return false;
    GameSaveData stamped = *s;
    stamped.magic = DGS_SAVE_MAGIC;
    stamped.version = DGS_SAVE_VERSION;
    stamped.crc32 = dgs_save_compute_crc(&stamped);

    char tmp_path[512];
    char bak_path[512];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);
    snprintf(bak_path, sizeof(bak_path), "%s.bak", path);

    if (!write_file_exact(tmp_path, &stamped, sizeof(stamped))) {
        return false;
    }

    /* Keep previous valid file as .bak before replacing */
    GameSaveData prev;
    if (read_file_exact(path, &prev) && dgs_save_validate(&prev)) {
        (void)write_file_exact(bak_path, &prev, sizeof(prev));
    }

    remove(path);
    if (rename(tmp_path, path) != 0) {
        remove(tmp_path);
        return false;
    }
    return true;
}

SaveLoadResult dgs_save_load(const char *path, GameSaveData *out) {
    if (!out) return SAVE_LOAD_DEFAULT_NEW;
    dgs_save_defaults(out);
    if (!path || !path[0]) return SAVE_LOAD_DEFAULT_NEW;

    GameSaveData candidate;
    if (read_file_exact(path, &candidate) && dgs_save_validate(&candidate)) {
        *out = candidate;
        return SAVE_LOAD_OK;
    }

    bool primary_existed = false;
    FILE *probe = fopen(path, "rb");
    if (probe) {
        primary_existed = true;
        fclose(probe);
    }

    char bak_path[512];
    snprintf(bak_path, sizeof(bak_path), "%s.bak", path);
    if (read_file_exact(bak_path, &candidate) && dgs_save_validate(&candidate)) {
        *out = candidate;
        (void)dgs_save_write_atomic(path, &candidate);
        return SAVE_LOAD_RECOVERED_BACKUP;
    }

    dgs_save_defaults(out);
    return primary_existed ? SAVE_LOAD_CORRUPT_RESET : SAVE_LOAD_DEFAULT_NEW;
}

bool dgs_save_delete(const char *path) {
    if (!path) return false;
    char bak_path[512];
    snprintf(bak_path, sizeof(bak_path), "%s.bak", path);
    int r1 = remove(path);
    int r2 = remove(bak_path);
    return r1 == 0 || r2 == 0;
}
