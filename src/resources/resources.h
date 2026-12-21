#ifndef DGS_RESOURCES_H
#define DGS_RESOURCES_H

#include <stdbool.h>

typedef struct {
    bool manifest_found;
    bool using_external_assets;
    int manifest_version;
    int asset_count;
    char mode[32];
    char engine_hint[32];
    char status_msg[96];
} DgsResourceManifest;

void dgs_resources_init(DgsResourceManifest *m);
bool dgs_resources_load_manifest(DgsResourceManifest *m, const char *path);

#endif
