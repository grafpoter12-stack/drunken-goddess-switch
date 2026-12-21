#include "resources.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool extract_string_field(const char *json, const char *key, char *out, size_t cap) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return false;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == ':' || *p == '\r' || *p == '\n') p++;
    if (*p != '"') return false;
    p++;
    size_t n = 0;
    while (*p && *p != '"' && n + 1 < cap) {
        out[n++] = *p++;
    }
    out[n] = '\0';
    return true;
}

static bool extract_int_field(const char *json, const char *key, int *out) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return false;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == ':' || *p == '\r' || *p == '\n') p++;
    char *end = NULL;
    long v = strtol(p, &end, 10);
    if (end == p) return false;
    *out = (int)v;
    return true;
}

void dgs_resources_init(DgsResourceManifest *m) {
    memset(m, 0, sizeof(*m));
    strncpy(m->mode, "procedural_fallback", sizeof(m->mode) - 1);
    strncpy(m->engine_hint, "none", sizeof(m->engine_hint) - 1);
    strncpy(m->status_msg, "Procedural fallback active (no external manifest)", sizeof(m->status_msg) - 1);
}

bool dgs_resources_load_manifest(DgsResourceManifest *m, const char *path) {
    dgs_resources_init(m);
    if (!path || !path[0]) return false;

    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(m->status_msg, sizeof(m->status_msg), "No manifest at path; procedural mode");
        return false;
    }

    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';

    int ver = 0;
    if (!extract_int_field(buf, "manifest_version", &ver) || ver < 1) {
        snprintf(m->status_msg, sizeof(m->status_msg), "Invalid manifest_version; fallback");
        return false;
    }

    m->manifest_found = true;
    m->manifest_version = ver;
    extract_int_field(buf, "asset_count", &m->asset_count);
    extract_string_field(buf, "mode", m->mode, sizeof(m->mode));
    extract_string_field(buf, "engine_hint", m->engine_hint, sizeof(m->engine_hint));

    if (strcmp(m->mode, "external_assets") == 0 && m->asset_count > 0) {
        m->using_external_assets = true;
        snprintf(m->status_msg, sizeof(m->status_msg), "Manifest v%d: %d external assets", ver, m->asset_count);
    } else {
        m->using_external_assets = false;
        snprintf(m->status_msg, sizeof(m->status_msg), "Manifest v%d: procedural fallback", ver);
    }
    return true;
}
