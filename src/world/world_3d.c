#include "world_3d.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t read_u16_le(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t read_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static float read_f32_le(const uint8_t *p) {
    uint32_t v = read_u32_le(p);
    float f;
    memcpy(&f, &v, 4);
    return f;
}

bool dgs_dmesh_load(const char *path, DgsMeshData *out_mesh) {
    if (!path || !out_mesh) return false;
    memset(out_mesh, 0, sizeof(*out_mesh));

    FILE *fp = fopen(path, "rb");
    if (!fp) return false;

    uint8_t hdr[44];
    if (fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr) || memcmp(hdr, "DMSH", 4) != 0) {
        fclose(fp);
        return false;
    }

    uint32_t version = read_u32_le(hdr + 4);
    uint32_t nv = read_u32_le(hdr + 8);
    uint32_t ni = read_u32_le(hdr + 12);
    uint32_t ns = read_u32_le(hdr + 16);
    if (version != 1 || nv == 0 || nv > 500000 || ni > 1500000 || ns > 64) {
        fclose(fp);
        return false;
    }

    for (int i = 0; i < 3; i++) {
        out_mesh->bbox_min[i] = read_f32_le(hdr + 20 + i * 4);
        out_mesh->bbox_max[i] = read_f32_le(hdr + 32 + i * 4);
    }

    out_mesh->num_vertices = nv;
    out_mesh->num_indices = ni;
    out_mesh->num_submeshes = ns;
    out_mesh->vertices = (DgsMeshVertex *)calloc(nv, sizeof(DgsMeshVertex));
    out_mesh->indices = ni ? (uint32_t *)calloc(ni, sizeof(uint32_t)) : NULL;
    out_mesh->submeshes = ns ? (DgsMeshSubmesh *)calloc(ns, sizeof(DgsMeshSubmesh)) : NULL;
    if (!out_mesh->vertices || (ni && !out_mesh->indices) || (ns && !out_mesh->submeshes)) {
        dgs_dmesh_free(out_mesh);
        fclose(fp);
        return false;
    }

    for (uint32_t i = 0; i < nv; i++) {
        uint8_t b[32];
        if (fread(b, 1, 32, fp) != 32) {
            dgs_dmesh_free(out_mesh);
            fclose(fp);
            return false;
        }
        out_mesh->vertices[i].x = read_f32_le(b + 0);
        out_mesh->vertices[i].y = read_f32_le(b + 4);
        out_mesh->vertices[i].z = read_f32_le(b + 8);
        out_mesh->vertices[i].nx = read_f32_le(b + 12);
        out_mesh->vertices[i].ny = read_f32_le(b + 16);
        out_mesh->vertices[i].nz = read_f32_le(b + 20);
        out_mesh->vertices[i].u = read_f32_le(b + 24);
        out_mesh->vertices[i].v = read_f32_le(b + 28);
    }

    for (uint32_t i = 0; i < ni; i++) {
        uint8_t b[4];
        if (fread(b, 1, 4, fp) != 4) {
            dgs_dmesh_free(out_mesh);
            fclose(fp);
            return false;
        }
        out_mesh->indices[i] = read_u32_le(b);
    }

    for (uint32_t i = 0; i < ns; i++) {
        uint8_t b[88];
        if (fread(b, 1, 88, fp) != 88) {
            dgs_dmesh_free(out_mesh);
            fclose(fp);
            return false;
        }
        out_mesh->submeshes[i].index_offset = read_u32_le(b + 0);
        out_mesh->submeshes[i].index_count = read_u32_le(b + 4);
        memcpy(out_mesh->submeshes[i].tex_name, b + 8, 63);
        out_mesh->submeshes[i].tex_name[63] = '\0';
        for (int k = 0; k < 4; k++) {
            out_mesh->submeshes[i].tint[k] = read_f32_le(b + 72 + k * 4);
        }
    }

    fclose(fp);
    return true;
}

void dgs_dmesh_free(DgsMeshData *mesh) {
    if (!mesh) return;
    free(mesh->vertices);
    free(mesh->indices);
    free(mesh->submeshes);
    memset(mesh, 0, sizeof(*mesh));
}

bool dgs_dscene_load(const char *path, DgsSceneWorld *out_scene) {
    if (!path || !out_scene) return false;
    memset(out_scene, 0, sizeof(*out_scene));

    FILE *fp = fopen(path, "rb");
    if (!fp) return false;

    uint8_t hdr[28];
    if (fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr) || memcmp(hdr, "DSCN", 4) != 0) {
        fclose(fp);
        return false;
    }

    uint32_t ver = read_u32_le(hdr + 4);
    uint32_t nm = read_u32_le(hdr + 8);
    uint32_t nt = read_u32_le(hdr + 12);
    uint32_t ni = read_u32_le(hdr + 16);
    uint32_t nl = read_u32_le(hdr + 20);
    uint32_t nk = read_u32_le(hdr + 24);
    if (ver != 1 || nm > 1024 || nt > 2048 || ni > 4096 || nl > 256 || nk > 128) {
        fclose(fp);
        return false;
    }

    out_scene->num_meshes = nm;
    out_scene->num_textures = nt;
    out_scene->num_instances = ni;
    out_scene->num_lights = nl;
    out_scene->num_interactables = nk;

    if (nm) out_scene->mesh_names = calloc(nm, 64);
    if (nt) out_scene->tex_names = calloc(nt, 64);
    if (ni) out_scene->instances = calloc(ni, sizeof(DgsSceneInstance));
    if (nl) out_scene->lights = calloc(nl, sizeof(DgsSceneLight));
    if (nk) out_scene->interactables = calloc(nk, sizeof(DgsSceneInteractable));

    if ((nm && !out_scene->mesh_names) || (nt && !out_scene->tex_names) ||
        (ni && !out_scene->instances) || (nl && !out_scene->lights) ||
        (nk && !out_scene->interactables)) {
        dgs_dscene_free(out_scene);
        fclose(fp);
        return false;
    }

    if (nm && fread(out_scene->mesh_names, 64, nm, fp) != nm) goto fail;
    for (uint32_t i = 0; i < nm; i++) out_scene->mesh_names[i][63] = '\0';

    if (nt && fread(out_scene->tex_names, 64, nt, fp) != nt) goto fail;
    for (uint32_t i = 0; i < nt; i++) out_scene->tex_names[i][63] = '\0';

    for (uint32_t i = 0; i < ni; i++) {
        uint8_t b[88];
        if (fread(b, 1, 88, fp) != 88) goto fail;
        out_scene->instances[i].mesh_id = read_u16_le(b + 0);
        out_scene->instances[i].override_tex_id = read_u16_le(b + 2);
        out_scene->instances[i].flags = b[4];
        for (int k = 0; k < 16; k++) out_scene->instances[i].model[k] = read_f32_le(b + 8 + k * 4);
        for (int k = 0; k < 4; k++) out_scene->instances[i].tint[k] = read_f32_le(b + 72 + k * 4);
    }

    for (uint32_t i = 0; i < nl; i++) {
        uint8_t b[48];
        if (fread(b, 1, 48, fp) != 48) goto fail;
        out_scene->lights[i].type = b[0];
        out_scene->lights[i].mode = b[1];
        for (int k = 0; k < 3; k++) out_scene->lights[i].pos[k] = read_f32_le(b + 4 + k * 4);
        for (int k = 0; k < 3; k++) out_scene->lights[i].dir[k] = read_f32_le(b + 16 + k * 4);
        for (int k = 0; k < 3; k++) out_scene->lights[i].color[k] = read_f32_le(b + 28 + k * 4);
        out_scene->lights[i].intensity = read_f32_le(b + 40);
        out_scene->lights[i].radius = read_f32_le(b + 44);
    }

    for (uint32_t i = 0; i < nk; i++) {
        uint8_t b[64];
        if (fread(b, 1, 64, fp) != 64) goto fail;
        for (int k = 0; k < 3; k++) out_scene->interactables[i].pos[k] = read_f32_le(b + k * 4);
        out_scene->interactables[i].spot_id = (int32_t)read_u32_le(b + 12);
        memcpy(out_scene->interactables[i].label, b + 16, 47);
        out_scene->interactables[i].label[47] = '\0';
    }

    fclose(fp);
    out_scene->loaded = true;
    return true;

fail:
    dgs_dscene_free(out_scene);
    fclose(fp);
    return false;
}

void dgs_dscene_free(DgsSceneWorld *scene) {
    if (!scene) return;
    free(scene->mesh_names);
    free(scene->tex_names);
    free(scene->instances);
    free(scene->lights);
    free(scene->interactables);
    memset(scene, 0, sizeof(*scene));
}

int dgs_dscene_nearest_interactable(const DgsSceneWorld *scene, float px, float py, float pz, float max_dist_m, float *out_dist_m) {
    if (!scene || !scene->loaded) return -1;
    int best = -1;
    float best_d = max_dist_m;
    for (uint32_t i = 0; i < scene->num_interactables; i++) {
        float dx = scene->interactables[i].pos[0] - px;
        float dy = scene->interactables[i].pos[1] - py;
        float dz = scene->interactables[i].pos[2] - pz;
        float d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d <= best_d) {
            best_d = d;
            best = (int)i;
        }
    }
    if (out_dist_m) *out_dist_m = best_d;
    return best;
}
