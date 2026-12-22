#ifndef DGS_WORLD_3D_H
#define DGS_WORLD_3D_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
} DgsMeshVertex;

typedef struct {
    uint32_t index_offset;
    uint32_t index_count;
    char tex_name[64];
    float tint[4];
} DgsMeshSubmesh;

typedef struct {
    uint32_t num_vertices;
    uint32_t num_indices;
    uint32_t num_submeshes;
    float bbox_min[3];
    float bbox_max[3];
    DgsMeshVertex *vertices;
    uint32_t *indices;
    DgsMeshSubmesh *submeshes;
} DgsMeshData;

typedef struct {
    uint16_t mesh_id;
    uint16_t override_tex_id; /* 0xFFFF = use submesh default */
    uint8_t flags;            /* bit2=0x04 maingame only, bit3=0x08 search only */
    float model[16];          /* column-major 4x4 */
    float tint[4];
} DgsSceneInstance;

typedef struct {
    uint8_t type;             /* 0=dir, 1=point, 2=spot */
    uint8_t mode;             /* 0=both, 1=maingame, 2=search */
    float pos[3];
    float dir[3];
    float color[3];
    float intensity;
    float radius;
} DgsSceneLight;

typedef struct {
    float pos[3];
    int32_t spot_id;
    char label[48];
} DgsSceneInteractable;

typedef struct {
    uint32_t num_meshes;
    uint32_t num_textures;
    uint32_t num_instances;
    uint32_t num_lights;
    uint32_t num_interactables;
    char (*mesh_names)[64];
    char (*tex_names)[64];
    DgsSceneInstance *instances;
    DgsSceneLight *lights;
    DgsSceneInteractable *interactables;
    bool loaded;
} DgsSceneWorld;

bool dgs_dmesh_load(const char *path, DgsMeshData *out_mesh);
void dgs_dmesh_free(DgsMeshData *mesh);

bool dgs_dscene_load(const char *path, DgsSceneWorld *out_scene);
void dgs_dscene_free(DgsSceneWorld *scene);

/* Returns index in scene->interactables within max_dist_m, or -1 if none. */
int dgs_dscene_nearest_interactable(const DgsSceneWorld *scene, float px, float py, float pz, float max_dist_m, float *out_dist_m);

#endif
