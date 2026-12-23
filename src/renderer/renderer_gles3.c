#include "renderer_gles3.h"
#include "font_8x8.h"

#include <GLES3/gl3.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_GPU_MESHES   256
#define MAX_GPU_TEX      512
#define MAX_TEXT_CACHE   64
#define MAX_LIGHTS_GPU   8

typedef struct {
    GLuint vbo;
    GLuint ibo;
    uint32_t num_submeshes;
    struct {
        uint32_t index_offset;
        uint32_t index_count;
        int tex_idx; /* index into gpu_tex, -1 if none */
        float tint[4];
    } submeshes[32];
} GpuMesh;

typedef struct {
    char stem[64];
    GLuint gl_id;
    int w;
    int h;
} GpuTex;

typedef struct {
    uint32_t hash;
    int scale;
    uint32_t rgba_pack;
    char sample[48];
    GLuint gl_id;
    int w;
    int h;
    uint32_t last_used;
} TextCacheSlot;

struct DgsRenderer3D {
    SDL_Window *window;
    SDL_GLContext gl_ctx;
    char data_dir[256];

    TTF_Font *font_sm;
    TTF_Font *font_md;
    TTF_Font *font_lg;
    bool has_ttf;

    /* Shader programs */
    GLuint prog_3d;
    GLuint prog_yuv;
    GLuint prog_2d;

    /* 3D uniform locations */
    GLint u3d_mvp, u3d_model, u3d_tint, u3d_cam, u3d_has_tex, u3d_tex;
    GLint u3d_fog_col, u3d_fog_dens, u3d_time, u3d_intox;
    GLint u3d_num_lights, u3d_lpos, u3d_lcol, u3d_lrad;

    /* YUV uniform locations */
    GLint uyuv_mvp, uyuv_tex_y, uyuv_tex_u, uyuv_tex_v, uyuv_ck, uyuv_alpha;

    /* 2D uniform locations */
    GLint u2d_ortho, u2d_rect, u2d_color, u2d_has_tex, u2d_tex;

    /* Shared unit quad VBO/VAO + persistent streaming quad VBO */
    GLuint quad_vbo;
    GLuint stream_vbo;
    GLuint dummy_vao;
    GLuint white_tex;

    /* Video YUV GL textures */
    GLuint yuv_tex[3];
    int yuv_tex_w;
    int yuv_tex_h;
    const DgsVideoPlayer *last_yuv_vp;

    DgsRendererDiag diag;

    /* Scene GPU assets */
    const DgsSceneWorld *scene;
    GpuMesh gpu_meshes[MAX_GPU_MESHES];
    int scene_mesh_map[1024]; /* scene mesh_id -> gpu_meshes idx */
    int scene_tex_map[2048];  /* scene tex_id -> gpu_tex idx */
    int num_gpu_meshes;

    GpuTex gpu_tex[MAX_GPU_TEX];
    int num_gpu_tex;

    /* 3D glass fallback mesh (cup cylinder/cone) */
    GLuint glass_vbo;
    GLuint glass_ibo;
    uint32_t glass_idx_count;

    /* Camera state */
    float cam_pos[3];
    float cam_yaw;
    float cam_pitch;
    float cam_fov;
    float intox;
    float mat_vp[16];

    /* Text texture cache */
    TextCacheSlot text_cache[MAX_TEXT_CACHE];
    uint32_t frame_counter;
};

static GLuint compile_shader(GLenum type, const char *src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, NULL);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char logbuf[512];
        glGetShaderInfoLog(sh, sizeof(logbuf), NULL, logbuf);
        fprintf(stderr, "GLES3 shader compile error: %s\n", logbuf);
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

static GLuint link_program(const char *vs_src, const char *fs_src) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_src);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0;
    }
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

static const char *VS_3D =
    "#version 300 es\n"
    "layout(location=0) in vec3 aPos;\n"
    "layout(location=1) in vec3 aNrm;\n"
    "layout(location=2) in vec2 aUv;\n"
    "uniform mat4 uMvp;\n"
    "uniform mat4 uModel;\n"
    "uniform float uTime;\n"
    "uniform float uIntox;\n"
    "out vec3 vWorldPos;\n"
    "out vec3 vNormal;\n"
    "out vec2 vUv;\n"
    "void main() {\n"
    "  vec4 wp = uModel * vec4(aPos, 1.0);\n"
    "  if (uIntox > 0.05) {\n"
    "    wp.x += sin(uTime * 1.9 + wp.y * 1.2) * 0.018 * uIntox;\n"
    "  }\n"
    "  vWorldPos = wp.xyz;\n"
    "  vNormal = normalize(mat3(uModel) * aNrm);\n"
    "  vUv = aUv;\n"
    "  gl_Position = uMvp * wp;\n"
    "}\n";

static const char *FS_3D =
    "#version 300 es\n"
    "precision mediump float;\n"
    "in vec3 vWorldPos;\n"
    "in vec3 vNormal;\n"
    "in vec2 vUv;\n"
    "uniform sampler2D uTex;\n"
    "uniform int uHasTex;\n"
    "uniform vec4 uTint;\n"
    "uniform vec3 uCamPos;\n"
    "uniform vec3 uFogCol;\n"
    "uniform float uFogDens;\n"
    "uniform int uNumLights;\n"
    "uniform vec3 uLightPos[8];\n"
    "uniform vec3 uLightCol[8];\n"
    "uniform float uLightRad[8];\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "  vec4 base = (uHasTex != 0) ? texture(uTex, vUv) : vec4(0.75, 0.72, 0.70, 1.0);\n"
    "  base *= uTint;\n"
    "  if (base.a < 0.15) discard;\n"
    "  vec3 n = normalize(vNormal);\n"
    "  vec3 viewDir = normalize(uCamPos - vWorldPos);\n"
    "  /* Warm atmospheric bar ambient + top fill */\n"
    "  float hemi = 0.5 + 0.5 * n.y;\n"
    "  vec3 lit = mix(vec3(0.10, 0.07, 0.12), vec3(0.28, 0.21, 0.18), hemi);\n"
    "  /* Soft directional key light from front-top */\n"
    "  vec3 keyDir = normalize(vec3(0.25, 0.85, 0.45));\n"
    "  lit += vec3(0.35, 0.26, 0.22) * max(dot(n, keyDir), 0.0);\n"
    "  for (int i = 0; i < 8; i++) {\n"
    "    if (i >= uNumLights) break;\n"
    "    vec3 toL = uLightPos[i] - vWorldPos;\n"
    "    float d = length(toL);\n"
    "    float r = max(uLightRad[i], 0.5);\n"
    "    if (d < r) {\n"
    "      float att = clamp(1.0 - d / r, 0.0, 1.0);\n"
    "      att = att * att;\n"
    "      float ndl = max(dot(n, normalize(toL)), 0.0) * 0.75 + 0.25;\n"
    "      lit += uLightCol[i] * ndl * att;\n"
    "    }\n"
    "  }\n"
    "  float rim = pow(1.0 - max(dot(n, viewDir), 0.0), 3.0) * 0.18;\n"
    "  vec3 col = base.rgb * lit + vec3(0.18, 0.08, 0.22) * rim;\n"
    "  float dist = length(uCamPos - vWorldPos);\n"
    "  float fog = clamp(1.0 - exp(-dist * uFogDens), 0.0, 0.82);\n"
    "  col = mix(col, uFogCol, fog);\n"
    "  FragColor = vec4(col, base.a);\n"
    "}\n";

static const char *VS_YUV =
    "#version 300 es\n"
    "layout(location=0) in vec2 aPos;\n"
    "layout(location=1) in vec2 aUv;\n"
    "uniform mat4 uMvp;\n"
    "out vec2 vUv;\n"
    "void main() {\n"
    "  vUv = aUv;\n"
    "  gl_Position = uMvp * vec4(aPos.x, aPos.y, 0.0, 1.0);\n"
    "}\n";

static const char *FS_YUV =
    "#version 300 es\n"
    "precision mediump float;\n"
    "in vec2 vUv;\n"
    "uniform sampler2D uTexY;\n"
    "uniform sampler2D uTexU;\n"
    "uniform sampler2D uTexV;\n"
    "uniform float uChromaKey;\n"
    "uniform float uAlpha;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "  float y = texture(uTexY, vUv).r;\n"
    "  float u = texture(uTexU, vUv).r - 0.5;\n"
    "  float v = texture(uTexV, vUv).r - 0.5;\n"
    "  float r = y + 1.402 * v;\n"
    "  float g = y - 0.344136 * u - 0.714136 * v;\n"
    "  float b = y + 1.772 * u;\n"
    "  vec3 rgb = clamp(vec3(r, g, b), 0.0, 1.0);\n"
    "  float alpha = uAlpha;\n"
    "  if (uChromaKey > 0.5) {\n"
    "    float maxRB = max(rgb.r, rgb.b);\n"
    "    float gDiff = rgb.g - maxRB;\n"
    "    if (gDiff > 0.22 && rgb.g > 0.25) discard;\n"
    "    float edge = 1.0 - smoothstep(0.08, 0.22, gDiff);\n"
    "    alpha *= edge;\n"
    "    if (alpha < 0.05) discard;\n"
    "    /* Subtle green despill on silhouette */\n"
    "    if (gDiff > 0.02) rgb.g = mix(rgb.g, maxRB + 0.02, 0.75);\n"
    "  }\n"
    "  FragColor = vec4(rgb, alpha);\n"
    "}\n";

static const char *VS_2D =
    "#version 300 es\n"
    "layout(location=0) in vec2 aPos;\n"
    "layout(location=1) in vec2 aUv;\n"
    "uniform vec4 uRect;\n"
    "uniform mat4 uOrtho;\n"
    "out vec2 vUv;\n"
    "void main() {\n"
    "  vec2 p = uRect.xy + aPos * uRect.zw;\n"
    "  vUv = aUv;\n"
    "  gl_Position = uOrtho * vec4(p, 0.0, 1.0);\n"
    "}\n";

static const char *FS_2D =
    "#version 300 es\n"
    "precision mediump float;\n"
    "in vec2 vUv;\n"
    "uniform vec4 uColor;\n"
    "uniform int uHasTex;\n"
    "uniform sampler2D uTex;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "  vec4 c = (uHasTex != 0) ? texture(uTex, vUv) * uColor : uColor;\n"
    "  if (c.a < 0.01) discard;\n"
    "  FragColor = c;\n"
    "}\n";

static void mat4_mul_f(float *out, const float *a, const float *b) {
    float t[16];
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            t[col * 4 + row] = a[0 * 4 + row] * b[col * 4 + 0] +
                               a[1 * 4 + row] * b[col * 4 + 1] +
                               a[2 * 4 + row] * b[col * 4 + 2] +
                               a[3 * 4 + row] * b[col * 4 + 3];
        }
    }
    memcpy(out, t, sizeof(t));
}

static void mat4_perspective(float *m, float fov_deg, float aspect, float znear, float zfar) {
    memset(m, 0, 64);
    float f = 1.0f / tanf((fov_deg * 0.5f) * (3.14159265f / 180.0f));
    m[0] = f / aspect;
    m[5] = f;
    m[10] = (zfar + znear) / (znear - zfar);
    m[11] = -1.0f;
    m[14] = (2.0f * zfar * znear) / (znear - zfar);
}

static void mat4_lookat(float *m, float ex, float ey, float ez,
                        float fx, float fy, float fz) {
    float len = sqrtf(fx * fx + fy * fy + fz * fz);
    if (len < 1e-5f) { fx = 0; fy = 0; fz = -1; }
    else { fx /= len; fy /= len; fz /= len; }

    /* right = forward x up(0,1,0) = (-fz, 0, fx) */
    float rx = -fz, ry = 0.0f, rz = fx;
    float rlen = sqrtf(rx * rx + rz * rz);
    if (rlen < 1e-5f) { rx = 1; ry = 0; rz = 0; }
    else { rx /= rlen; rz /= rlen; }

    /* true_up = right x forward */
    float ux = ry * fz - rz * fy;
    float uy = rz * fx - rx * fz;
    float uz = rx * fy - ry * fx;

    m[0] = rx;  m[4] = ry;  m[8]  = rz;  m[12] = -(rx * ex + ry * ey + rz * ez);
    m[1] = ux;  m[5] = uy;  m[9]  = uz;  m[13] = -(ux * ex + uy * ey + uz * ez);
    m[2] = -fx; m[6] = -fy; m[10] = -fz; m[14] =  (fx * ex + fy * ey + fz * ez);
    m[3] = 0.0f; m[7] = 0.0f; m[11] = 0.0f; m[15] = 1.0f;
}

static void mat4_ortho(float *m, float l, float r, float b, float t) {
    memset(m, 0, 64);
    m[0] = 2.0f / (r - l);
    m[5] = 2.0f / (t - b);
    m[10] = -1.0f;
    m[12] = -(r + l) / (r - l);
    m[13] = -(t + b) / (t - b);
    m[15] = 1.0f;
}

static int load_or_find_tex(DgsRenderer3D *r, const char *stem) {
    if (!r || !stem || !stem[0]) return -1;
    for (int i = 0; i < r->num_gpu_tex; i++) {
        if (strcmp(r->gpu_tex[i].stem, stem) == 0) return i;
    }
    if (r->num_gpu_tex >= MAX_GPU_TEX) return -1;

    char path[512];
    snprintf(path, sizeof(path), "%s/textures/%s.png", r->data_dir, stem);
    SDL_Surface *raw = IMG_Load(path);
    if (!raw) {
        fprintf(stderr, "[tex] WARN IMG_Load(%s): %s\n", path, IMG_GetError());
        return -1;
    }

    SDL_Surface *rgba = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(raw);
    if (!rgba) return -1;

    GLuint tid = 0;
    glGenTextures(1, &tid);
    glBindTexture(GL_TEXTURE_2D, tid);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgba->w, rgba->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    int slot = r->num_gpu_tex++;
    snprintf(r->gpu_tex[slot].stem, sizeof(r->gpu_tex[slot].stem), "%s", stem);
    r->gpu_tex[slot].gl_id = tid;
    r->gpu_tex[slot].w = rgba->w;
    r->gpu_tex[slot].h = rgba->h;
    SDL_FreeSurface(rgba);
    return slot;
}

static void build_glass_mesh(DgsRenderer3D *r) {
    /* Procedural beveled shot glass (~6.5 cm wide, 9 cm tall) */
    const int segs = 16;
    DgsMeshVertex v[(16 + 1) * 3];
    uint32_t idx[16 * 12];
    int vc = 0, ic = 0;
    for (int ring = 0; ring < 3; ring++) {
        float y = (ring == 0) ? 0.0f : ((ring == 1) ? 0.02f : 0.095f);
        float rad = (ring == 0) ? 0.026f : ((ring == 1) ? 0.028f : 0.036f);
        for (int s = 0; s <= segs; s++) {
            float a = (float)s * (6.2831853f / (float)segs);
            float ca = cosf(a), sa = sinf(a);
            v[vc].x = ca * rad;
            v[vc].y = y;
            v[vc].z = sa * rad;
            v[vc].nx = ca;
            v[vc].ny = (ring == 2) ? 0.2f : 0.05f;
            v[vc].nz = sa;
            v[vc].u = (float)s / (float)segs;
            v[vc].v = (float)ring * 0.5f;
            vc++;
        }
    }
    for (int ring = 0; ring < 2; ring++) {
        int b0 = ring * (segs + 1);
        int b1 = (ring + 1) * (segs + 1);
        for (int s = 0; s < segs; s++) {
            idx[ic++] = (uint32_t)(b0 + s);
            idx[ic++] = (uint32_t)(b1 + s);
            idx[ic++] = (uint32_t)(b1 + s + 1);
            idx[ic++] = (uint32_t)(b0 + s);
            idx[ic++] = (uint32_t)(b1 + s + 1);
            idx[ic++] = (uint32_t)(b0 + s + 1);
        }
    }
    glGenBuffers(1, &r->glass_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, r->glass_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(vc * sizeof(DgsMeshVertex)), v, GL_STATIC_DRAW);
    glGenBuffers(1, &r->glass_ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->glass_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(ic * sizeof(uint32_t)), idx, GL_STATIC_DRAW);
    r->glass_idx_count = (uint32_t)ic;
}

DgsRenderer3D *dgs_r3d_create(const char *title, const char *data_dir) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        return NULL;
    }
    IMG_Init(IMG_INIT_PNG);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window *win = SDL_CreateWindow(title ? title : "Drunken Goddess",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    if (!win) return NULL;
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) {
        SDL_DestroyWindow(win);
        return NULL;
    }
    SDL_GL_SetSwapInterval(1);

    DgsRenderer3D *r = (DgsRenderer3D *)calloc(1, sizeof(DgsRenderer3D));
    if (!r) {
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        return NULL;
    }
    r->window = win;
    r->gl_ctx = ctx;
    if (data_dir) snprintf(r->data_dir, sizeof(r->data_dir), "%s", data_dir);

    for (int i = 0; i < 1024; i++) r->scene_mesh_map[i] = -1;
    for (int i = 0; i < 2048; i++) r->scene_tex_map[i] = -1;

    glGenVertexArrays(1, &r->dummy_vao);
    glBindVertexArray(r->dummy_vao);

    r->prog_3d = link_program(VS_3D, FS_3D);
    r->prog_yuv = link_program(VS_YUV, FS_YUV);
    r->prog_2d = link_program(VS_2D, FS_2D);

    r->u3d_mvp = glGetUniformLocation(r->prog_3d, "uMvp");
    r->u3d_model = glGetUniformLocation(r->prog_3d, "uModel");
    r->u3d_tint = glGetUniformLocation(r->prog_3d, "uTint");
    r->u3d_cam = glGetUniformLocation(r->prog_3d, "uCamPos");
    r->u3d_has_tex = glGetUniformLocation(r->prog_3d, "uHasTex");
    r->u3d_tex = glGetUniformLocation(r->prog_3d, "uTex");
    r->u3d_fog_col = glGetUniformLocation(r->prog_3d, "uFogCol");
    r->u3d_fog_dens = glGetUniformLocation(r->prog_3d, "uFogDens");
    r->u3d_time = glGetUniformLocation(r->prog_3d, "uTime");
    r->u3d_intox = glGetUniformLocation(r->prog_3d, "uIntox");
    r->u3d_num_lights = glGetUniformLocation(r->prog_3d, "uNumLights");
    r->u3d_lpos = glGetUniformLocation(r->prog_3d, "uLightPos");
    r->u3d_lcol = glGetUniformLocation(r->prog_3d, "uLightCol");
    r->u3d_lrad = glGetUniformLocation(r->prog_3d, "uLightRad");

    r->uyuv_mvp = glGetUniformLocation(r->prog_yuv, "uMvp");
    r->uyuv_tex_y = glGetUniformLocation(r->prog_yuv, "uTexY");
    r->uyuv_tex_u = glGetUniformLocation(r->prog_yuv, "uTexU");
    r->uyuv_tex_v = glGetUniformLocation(r->prog_yuv, "uTexV");
    r->uyuv_ck = glGetUniformLocation(r->prog_yuv, "uChromaKey");
    r->uyuv_alpha = glGetUniformLocation(r->prog_yuv, "uAlpha");

    r->u2d_ortho = glGetUniformLocation(r->prog_2d, "uOrtho");
    r->u2d_rect = glGetUniformLocation(r->prog_2d, "uRect");
    r->u2d_color = glGetUniformLocation(r->prog_2d, "uColor");
    r->u2d_has_tex = glGetUniformLocation(r->prog_2d, "uHasTex");
    r->u2d_tex = glGetUniformLocation(r->prog_2d, "uTex");

    /* Unit quad [0..1] pos + UV */
    static const float qv[] = {
        0.0f, 0.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 1.0f,
        0.0f, 0.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 1.0f,
        0.0f, 1.0f, 0.0f, 1.0f
    };
    glGenBuffers(1, &r->quad_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, r->quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(qv), qv, GL_STATIC_DRAW);

    glGenBuffers(1, &r->stream_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, r->stream_vbo);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), qv, GL_STREAM_DRAW);

    uint32_t wpix = 0xFFFFFFFFu;
    glGenTextures(1, &r->white_tex);
    glBindTexture(GL_TEXTURE_2D, r->white_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &wpix);

    glGenTextures(3, r->yuv_tex);
    for (int i = 0; i < 3; i++) {
        glBindTexture(GL_TEXTURE_2D, r->yuv_tex[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    build_glass_mesh(r);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    return r;
}

void dgs_r3d_destroy(DgsRenderer3D *r) {
    if (!r) return;
    if (r->font_sm) TTF_CloseFont(r->font_sm);
    if (r->font_md) TTF_CloseFont(r->font_md);
    if (r->font_lg) TTF_CloseFont(r->font_lg);
    if (r->has_ttf) TTF_Quit();

    for (int i = 0; i < MAX_TEXT_CACHE; i++) {
        if (r->text_cache[i].gl_id) glDeleteTextures(1, &r->text_cache[i].gl_id);
    }
    for (int i = 0; i < r->num_gpu_tex; i++) {
        if (r->gpu_tex[i].gl_id) glDeleteTextures(1, &r->gpu_tex[i].gl_id);
    }
    for (int i = 0; i < r->num_gpu_meshes; i++) {
        if (r->gpu_meshes[i].vbo) glDeleteBuffers(1, &r->gpu_meshes[i].vbo);
        if (r->gpu_meshes[i].ibo) glDeleteBuffers(1, &r->gpu_meshes[i].ibo);
    }
    if (r->glass_vbo) glDeleteBuffers(1, &r->glass_vbo);
    if (r->glass_ibo) glDeleteBuffers(1, &r->glass_ibo);
    glDeleteTextures(3, r->yuv_tex);
    if (r->white_tex) glDeleteTextures(1, &r->white_tex);
    if (r->quad_vbo) glDeleteBuffers(1, &r->quad_vbo);
    if (r->stream_vbo) glDeleteBuffers(1, &r->stream_vbo);
    if (r->dummy_vao) glDeleteVertexArrays(1, &r->dummy_vao);
    if (r->prog_3d) glDeleteProgram(r->prog_3d);
    if (r->prog_yuv) glDeleteProgram(r->prog_yuv);
    if (r->prog_2d) glDeleteProgram(r->prog_2d);
    SDL_GL_DeleteContext(r->gl_ctx);
    SDL_DestroyWindow(r->window);
    IMG_Quit();
    free(r);
}

bool dgs_r3d_load_ttf(DgsRenderer3D *r, const char *ttf_path) {
    if (!r || !ttf_path) return false;
    if (TTF_Init() != 0) return false;
    r->font_sm = TTF_OpenFont(ttf_path, 18);
    r->font_md = TTF_OpenFont(ttf_path, 24);
    r->font_lg = TTF_OpenFont(ttf_path, 34);
    if (!r->font_sm || !r->font_md || !r->font_lg) return false;
    r->has_ttf = true;
    return true;
}

bool dgs_r3d_has_ttf(const DgsRenderer3D *r) {
    return r && r->has_ttf;
}

bool dgs_r3d_load_scene(DgsRenderer3D *r, const DgsSceneWorld *scene, const char *data_dir) {
    if (!r || !scene || !scene->loaded) return false;
    r->scene = scene;

    for (uint32_t i = 0; i < scene->num_meshes && r->num_gpu_meshes < MAX_GPU_MESHES; i++) {
        char mpath[512];
        snprintf(mpath, sizeof(mpath), "%s/meshes/%s.dmesh", data_dir, scene->mesh_names[i]);
        DgsMeshData md;
        if (!dgs_dmesh_load(mpath, &md)) {
            r->diag.failed_meshes++;
            continue;
        }

        int slot = r->num_gpu_meshes++;
        GpuMesh *gm = &r->gpu_meshes[slot];
        memset(gm, 0, sizeof(*gm));
        glGenBuffers(1, &gm->vbo);
        glBindBuffer(GL_ARRAY_BUFFER, gm->vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(md.num_vertices * sizeof(DgsMeshVertex)), md.vertices, GL_STATIC_DRAW);

        glGenBuffers(1, &gm->ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gm->ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(md.num_indices * sizeof(uint32_t)), md.indices, GL_STATIC_DRAW);

        gm->num_submeshes = md.num_submeshes > 32 ? 32 : md.num_submeshes;
        for (uint32_t s = 0; s < gm->num_submeshes; s++) {
            gm->submeshes[s].index_offset = md.submeshes[s].index_offset;
            gm->submeshes[s].index_count = md.submeshes[s].index_count;
            gm->submeshes[s].tex_idx = load_or_find_tex(r, md.submeshes[s].tex_name);
            if (md.submeshes[s].tex_name[0] && gm->submeshes[s].tex_idx < 0) {
                r->diag.failed_tex++;
            }
            memcpy(gm->submeshes[s].tint, md.submeshes[s].tint, 16);
        }
        r->scene_mesh_map[i] = slot;
        r->diag.scene_tris += md.num_indices / 3u;
        dgs_dmesh_free(&md);
    }

    for (uint32_t t = 0; t < scene->num_textures; t++) {
        r->scene_tex_map[t] = load_or_find_tex(r, scene->tex_names[t]);
        if (scene->tex_names[t][0] && r->scene_tex_map[t] < 0) r->diag.failed_tex++;
    }
    r->diag.num_gpu_meshes = r->num_gpu_meshes;
    r->diag.num_gpu_tex = r->num_gpu_tex;
    return true;
}

void dgs_r3d_warmup(DgsRenderer3D *r) {
    if (!r) return;
    /* Preload primary UI textures so transitions never hitch on Switch SD card reads */
    static const char *preload_ui[] = {
        "AA_logo",
        "BACCHUS_logo_mihon_EN",
        "Bacchus_GUI_16_Title_NEWGAME_Button_Normal",
        "Bacchus_GUI_16_Title_NEWGAME_Button_Hovered",
        "title03_Button_Normal_",
        "title03_Button_Hovered_",
        "Base_Button_Normal_",
        "Base_Button_Hovered_",
        "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox",
        "Bacchus_GUI_01_DaialogueBASE-02_Fam_Obi",
        "Bacchus_GUI_02_DaialogueSUB_DialogueBox_sub",
        "Bacchus_GUI_08_Money_Money_obi",
        "Bacchus_GUI_09_BOARDlayout_02_rule01",
        "T_MainGame_BeforeStart_V2_Obi",
        "line_alcohol",
        "POSEMENU",
        "EXPbar_Positive",
        "EXPbar_Negative",
        "obi_0316",
        "zabuton_Normal",
        "zabuton_Hover",
        "T_CARD_I_00_Check_010_LEVEL1",
        "T_CARD_I_01_Demonblessing_090_LEVEL1",
        "T_CARD_I_01_Resetshot_100_LEVEL1",
        "T_CARD_I_01_Cooldown_030_LEVEL1",
        "T_CARD_I_01_Madnessbell_060_LEVEL1",
        "T_ENDING_000", "T_ENDING_010", "T_ENDING_020", "T_ENDING_030",
        "T_ENDING_040", "T_ENDING_050", "T_ENDING_060", "T_ENDING_070",
        "T_ENDING_080", "T_ENDING_090", "T_ENDING_100",
        "T_SPECIALART_000", "T_SPECIALART_010", "T_SPECIALART_020"
    };
    for (size_t i = 0; i < sizeof(preload_ui) / sizeof(preload_ui[0]); i++) {
        (void)load_or_find_tex(r, preload_ui[i]);
    }
    r->diag.num_gpu_tex = r->num_gpu_tex;
    r->diag.warmed_up = (r->prog_3d != 0 && r->prog_yuv != 0 && r->prog_2d != 0);
}

void dgs_r3d_get_diag(const DgsRenderer3D *r, DgsRendererDiag *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!r) return;
    *out = r->diag;
    out->num_gpu_tex = r->num_gpu_tex;
}

void dgs_r3d_begin_frame(DgsRenderer3D *r, DgsColor clear_col) {
    if (!r) return;
    r->frame_counter++;
    glViewport(0, 0, 1280, 720);
    glClearColor(clear_col.r / 255.0f, clear_col.g / 255.0f, clear_col.b / 255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void dgs_r3d_end_frame(DgsRenderer3D *r) {
    if (!r) return;
    SDL_GL_SwapWindow(r->window);
}

void dgs_r3d_set_camera(DgsRenderer3D *r, float px, float py, float pz,
                        float yaw_deg, float pitch_deg, float fov_deg, float intox_0_1) {
    if (!r) return;
    r->cam_pos[0] = px; r->cam_pos[1] = py; r->cam_pos[2] = pz;
    r->cam_yaw = yaw_deg; r->cam_pitch = pitch_deg; r->cam_fov = fov_deg;
    r->intox = intox_0_1;

    float yr = yaw_deg * (3.14159265f / 180.0f);
    float pr = pitch_deg * (3.14159265f / 180.0f);
    float fx = cosf(pr) * cosf(yr);
    float fy = sinf(pr);
    float fz = cosf(pr) * sinf(yr);

    float proj[16], view[16];
    mat4_perspective(proj, fov_deg + intox_0_1 * 4.5f, 1280.0f / 720.0f, 0.08f, 45.0f);
    mat4_lookat(view, px, py, pz, fx, fy, fz);
    mat4_mul_f(r->mat_vp, proj, view);
}

static void bind_mesh_attribs(void) {
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(DgsMeshVertex), (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(DgsMeshVertex), (const void *)12);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(DgsMeshVertex), (const void *)24);
}

void dgs_r3d_draw_world(DgsRenderer3D *r, int mode_flags, float time_sec) {
    if (!r || !r->scene || !r->scene->loaded) return;

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE); /* Some UE walls/planes are single-sided with inverted winding; keep both faces safe */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(r->prog_3d);
    glUniformMatrix4fv(r->u3d_mvp, 1, GL_FALSE, r->mat_vp);
    glUniform3fv(r->u3d_cam, 1, r->cam_pos);
    glUniform3f(r->u3d_fog_col, 0.055f + r->intox * 0.06f, 0.032f, 0.065f);
    glUniform1f(r->u3d_fog_dens, 0.045f + r->intox * 0.025f);
    glUniform1f(r->u3d_time, time_sec);
    glUniform1f(r->u3d_intox, r->intox);

    /* Pack up to 8 active bar lights */
    float lpos[8 * 3], lcol[8 * 3], lrad[8];
    int lcnt = 0;
    for (uint32_t i = 0; i < r->scene->num_lights && lcnt < MAX_LIGHTS_GPU; i++) {
        const DgsSceneLight *L = &r->scene->lights[i];
        if (L->type == 0) continue;
        if (L->mode != 0 && L->mode != (uint8_t)mode_flags) continue;
        lpos[lcnt * 3 + 0] = L->pos[0];
        lpos[lcnt * 3 + 1] = L->pos[1];
        lpos[lcnt * 3 + 2] = L->pos[2];
        float flick = 0.92f + 0.08f * sinf(time_sec * 5.3f + (float)i * 1.7f);
        float boost = flick * (L->intensity > 500.0f ? 2.1f : (L->intensity > 50.0f ? 1.55f : 1.15f));
        lcol[lcnt * 3 + 0] = L->color[0] * boost;
        lcol[lcnt * 3 + 1] = L->color[1] * boost * 0.92f;
        lcol[lcnt * 3 + 2] = L->color[2] * boost * 0.85f;
        lrad[lcnt] = L->radius > 0.5f ? L->radius : 5.5f;
        lcnt++;
    }
    glUniform1i(r->u3d_num_lights, lcnt);
    if (lcnt > 0) {
        glUniform3fv(r->u3d_lpos, lcnt, lpos);
        glUniform3fv(r->u3d_lcol, lcnt, lcol);
        glUniform1fv(r->u3d_lrad, lcnt, lrad);
    }

    glActiveTexture(GL_TEXTURE0);
    glUniform1i(r->u3d_tex, 0);

    for (uint32_t i = 0; i < r->scene->num_instances; i++) {
        const DgsSceneInstance *inst = &r->scene->instances[i];
        if (inst->mesh_id >= 1024) continue;
        int gid = r->scene_mesh_map[inst->mesh_id];
        if (gid < 0) continue;
        const GpuMesh *gm = &r->gpu_meshes[gid];

        glUniformMatrix4fv(r->u3d_model, 1, GL_FALSE, inst->model);
        glBindBuffer(GL_ARRAY_BUFFER, gm->vbo);
        bind_mesh_attribs();
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gm->ibo);

        int ov_t = (inst->override_tex_id < 2048) ? r->scene_tex_map[inst->override_tex_id] : -1;
        for (uint32_t s = 0; s < gm->num_submeshes; s++) {
            int tid = (ov_t >= 0) ? ov_t : gm->submeshes[s].tex_idx;
            if (tid >= 0) {
                glBindTexture(GL_TEXTURE_2D, r->gpu_tex[tid].gl_id);
                glUniform1i(r->u3d_has_tex, 1);
            } else {
                glBindTexture(GL_TEXTURE_2D, r->white_tex);
                glUniform1i(r->u3d_has_tex, 0);
            }
            float t4[4] = {
                gm->submeshes[s].tint[0] * inst->tint[0],
                gm->submeshes[s].tint[1] * inst->tint[1],
                gm->submeshes[s].tint[2] * inst->tint[2],
                gm->submeshes[s].tint[3] * inst->tint[3]
            };
            glUniform4fv(r->u3d_tint, 1, t4);
            glDrawElements(GL_TRIANGLES, (GLsizei)gm->submeshes[s].index_count,
                           GL_UNSIGNED_INT, (const void *)(uintptr_t)(gm->submeshes[s].index_offset * 4u));
        }
    }
    glDisableVertexAttribArray(2);
}

void dgs_r3d_draw_counter_glasses(DgsRenderer3D *r, const ShotGlass *glasses, int count,
                                  int selected_idx, bool active_turn, float lift_anim, float time_sec) {
    if (!r || count <= 0 || !r->glass_vbo) return;
    glUseProgram(r->prog_3d);
    glUniformMatrix4fv(r->u3d_mvp, 1, GL_FALSE, r->mat_vp);
    glUniform1i(r->u3d_has_tex, 0);
    glBindTexture(GL_TEXTURE_2D, r->white_tex);
    glBindBuffer(GL_ARRAY_BUFFER, r->glass_vbo);
    bind_mesh_attribs();
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->glass_ibo);

    float spacing = 0.145f;
    float x0 = -0.5f * (float)(count - 1) * spacing;
    for (int i = 0; i < count; i++) {
        float x = x0 + (float)i * spacing;
        float y = 1.26f;
        float z = -1.40f;
        float scale = 1.15f;
        if (i == selected_idx && !glasses[i].consumed && active_turn) {
            y += 0.03f + 0.015f * sinf(time_sec * 5.0f) + lift_anim * 0.12f;
            scale = 1.32f;
        } else if (glasses[i].consumed) {
            scale = 0.72f;
        }
        float model[16] = {
            scale, 0, 0, 0,
            0, scale, 0, 0,
            0, 0, scale, 0,
            x, y, z, 1.0f
        };
        glUniformMatrix4fv(r->u3d_model, 1, GL_FALSE, model);

        float c[4] = {0.82f, 0.76f, 0.70f, 0.90f};
        if (glasses[i].consumed) {
            c[0] = 0.28f; c[1] = 0.25f; c[2] = 0.30f; c[3] = 0.45f;
        } else if (glasses[i].revealed) {
            if (glasses[i].abv == 0) { c[0] = 0.35f; c[1] = 0.92f; c[2] = 1.00f; }
            else if (glasses[i].abv >= 60) { c[0] = 1.00f; c[1] = 0.22f; c[2] = 0.30f; }
            else { c[0] = 1.00f; c[1] = 0.74f; c[2] = 0.25f; }
        } else if (i == selected_idx && active_turn) {
            c[0] = 1.00f; c[1] = 0.88f; c[2] = 0.42f;
        }
        glUniform4fv(r->u3d_tint, 1, c);
        glDrawElements(GL_TRIANGLES, (GLsizei)r->glass_idx_count, GL_UNSIGNED_INT, 0);
    }
    glDisableVertexAttribArray(2);
}

void dgs_r3d_draw_interact_beacons(DgsRenderer3D *r, const DgsSceneWorld *scene,
                                   int nearest_idx, float time_sec) {
    if (!r || !scene || !scene->loaded || !r->glass_vbo) return;
    glUseProgram(r->prog_3d);
    glUniformMatrix4fv(r->u3d_mvp, 1, GL_FALSE, r->mat_vp);
    glUniform1i(r->u3d_has_tex, 0);
    glBindTexture(GL_TEXTURE_2D, r->white_tex);
    glBindBuffer(GL_ARRAY_BUFFER, r->glass_vbo);
    bind_mesh_attribs();
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->glass_ibo);

    for (uint32_t i = 0; i < scene->num_interactables; i++) {
        float bob = 0.08f * sinf(time_sec * 3.0f + (float)i);
        float s = ((int)i == nearest_idx) ? 2.8f : 1.6f;
        float model[16] = {
            s, 0, 0, 0,
            0, s, 0, 0,
            0, 0, s, 0,
            scene->interactables[i].pos[0],
            scene->interactables[i].pos[1] + 0.15f + bob,
            scene->interactables[i].pos[2],
            1.0f
        };
        glUniformMatrix4fv(r->u3d_model, 1, GL_FALSE, model);
        float c[4] = {(int)i == nearest_idx ? 1.0f : 0.65f,
                      (int)i == nearest_idx ? 0.90f : 0.48f,
                      (int)i == nearest_idx ? 0.35f : 0.95f,
                      0.82f};
        glUniform4fv(r->u3d_tint, 1, c);
        glDrawElements(GL_TRIANGLES, (GLsizei)r->glass_idx_count, GL_UNSIGNED_INT, 0);
    }
    glDisableVertexAttribArray(2);
}

static bool upload_yuv_to_gl(DgsRenderer3D *r, DgsVideoPlayer *vp) {
    const uint8_t *y = NULL, *u = NULL, *v = NULL;
    int w = 0, h = 0;
    bool dirty = false;
    if (!dgs_video_lock_yuv(vp, &y, &u, &v, &w, &h, &dirty)) return false;

    if (dirty || vp != r->last_yuv_vp || w != r->yuv_tex_w || h != r->yuv_tex_h) {
        bool realloc_tex = (w != r->yuv_tex_w || h != r->yuv_tex_h);
        r->yuv_tex_w = w;
        r->yuv_tex_h = h;
        r->last_yuv_vp = vp;
        const uint8_t *planes[3] = {y, u, v};
        const int pw[3] = {w, w / 2, w / 2};
        const int ph[3] = {h, h / 2, h / 2};
        for (int i = 0; i < 3; i++) {
            glActiveTexture(GL_TEXTURE0 + (GLenum)i);
            glBindTexture(GL_TEXTURE_2D, r->yuv_tex[i]);
            if (realloc_tex) {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, pw[i], ph[i], 0, GL_RED, GL_UNSIGNED_BYTE, planes[i]);
            } else {
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pw[i], ph[i], GL_RED, GL_UNSIGNED_BYTE, planes[i]);
            }
        }
    }
    return true;
}

void dgs_r3d_draw_femme_billboard(DgsRenderer3D *r, DgsVideoPlayer *vp,
                                  float wx, float wy, float wz, float w_m, float h_m, float time_sec) {
    if (!r || !vp) return;
    if (!upload_yuv_to_gl(r, vp)) return;

    /* Orient Y-cylindrical quad facing camera */
    float dx = r->cam_pos[0] - wx;
    float dz = r->cam_pos[2] - wz;
    float dlen = sqrtf(dx * dx + dz * dz);
    float nx = dlen > 1e-4f ? dx / dlen : 0.0f;
    float nz = dlen > 1e-4f ? dz / dlen : 1.0f;
    float rx = nz;
    float rz = -nx;
    float bob = 0.012f * sinf(time_sec * 1.6f);

    float model[16] = {
        rx * w_m, 0.0f, rz * w_m, 0.0f,
        0.0f,     h_m,  0.0f,     0.0f,
        nx,       0.0f, nz,       0.0f,
        wx - 0.5f * rx * w_m, wy + bob, wz - 0.5f * rz * w_m, 1.0f
    };
    float mvp[16];
    mat4_mul_f(mvp, r->mat_vp, model);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(r->prog_yuv);
    glUniformMatrix4fv(r->uyuv_mvp, 1, GL_FALSE, mvp);
    for (int i = 0; i < 3; i++) {
        glActiveTexture(GL_TEXTURE0 + (GLenum)i);
        glBindTexture(GL_TEXTURE_2D, r->yuv_tex[i]);
    }
    glUniform1i(r->uyuv_tex_y, 0);
    glUniform1i(r->uyuv_tex_u, 1);
    glUniform1i(r->uyuv_tex_v, 2);
    glUniform1f(r->uyuv_ck, 1.0f);
    glUniform1f(r->uyuv_alpha, 1.0f);

    /* Use unit quad with UV v-flipped for bottom-up 3D quad */
    float q3d[] = {
        0.0f, 0.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f
    };
    glBindBuffer(GL_ARRAY_BUFFER, r->stream_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(q3d), q3d);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glActiveTexture(GL_TEXTURE0);
}

void dgs_r3d_draw_video_fullscreen(DgsRenderer3D *r, DgsVideoPlayer *vp, bool chromakey) {
    if (!r || !vp) return;
    if (!upload_yuv_to_gl(r, vp)) return;

    float mvp[16];
    mat4_ortho(mvp, 0.0f, 1280.0f, 720.0f, 0.0f);

    float w = 1280.0f, h = 720.0f, x = 0.0f, y = 0.0f;
    if (r->yuv_tex_w > 0 && r->yuv_tex_h > 0) {
        float sar = (float)r->yuv_tex_w / (float)r->yuv_tex_h;
        float dar = 1280.0f / 720.0f;
        if (sar > dar) { h = 1280.0f / sar; y = (720.0f - h) * 0.5f; }
        else { w = 720.0f * sar; x = (1280.0f - w) * 0.5f; }
    }

    float q[] = {
        x,     y,     0.0f, 0.0f,
        x + w, y,     1.0f, 0.0f,
        x + w, y + h, 1.0f, 1.0f,
        x,     y,     0.0f, 0.0f,
        x + w, y + h, 1.0f, 1.0f,
        x,     y + h, 0.0f, 1.0f
    };

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(r->prog_yuv);
    glUniformMatrix4fv(r->uyuv_mvp, 1, GL_FALSE, mvp);
    for (int i = 0; i < 3; i++) {
        glActiveTexture(GL_TEXTURE0 + (GLenum)i);
        glBindTexture(GL_TEXTURE_2D, r->yuv_tex[i]);
    }
    glUniform1i(r->uyuv_tex_y, 0);
    glUniform1i(r->uyuv_tex_u, 1);
    glUniform1i(r->uyuv_tex_v, 2);
    glUniform1f(r->uyuv_ck, chromakey ? 1.0f : 0.0f);
    glUniform1f(r->uyuv_alpha, 1.0f);

    glBindBuffer(GL_ARRAY_BUFFER, r->stream_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(q), q);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glActiveTexture(GL_TEXTURE0);
}

void dgs_r3d_begin_hud(DgsRenderer3D *r) {
    if (!r) return;
    float ortho[16];
    mat4_ortho(ortho, 0.0f, 1280.0f, 720.0f, 0.0f);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(r->prog_2d);
    glUniformMatrix4fv(r->u2d_ortho, 1, GL_FALSE, ortho);
    glUniform1i(r->u2d_tex, 0);
    glBindBuffer(GL_ARRAY_BUFFER, r->quad_vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
}

static void draw_2d_quad(DgsRenderer3D *r, float x, float y, float w, float h, DgsColor c, GLuint tex, int has_tex) {
    glUniform4f(r->u2d_rect, x, y, w, h);
    glUniform4f(r->u2d_color, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
    glUniform1i(r->u2d_has_tex, has_tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex ? tex : r->white_tex);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void dgs_r3d_rect_fill(DgsRenderer3D *r, int x, int y, int w, int h, DgsColor c) {
    if (!r || w <= 0 || h <= 0 || c.a == 0) return;
    draw_2d_quad(r, (float)x, (float)y, (float)w, (float)h, c, r->white_tex, 0);
}

void dgs_r3d_rect_outline(DgsRenderer3D *r, int x, int y, int w, int h, int t, DgsColor c) {
    if (!r || t <= 0 || w <= 0 || h <= 0) return;
    dgs_r3d_rect_fill(r, x, y, w, t, c);
    dgs_r3d_rect_fill(r, x, y + h - t, w, t, c);
    dgs_r3d_rect_fill(r, x, y, t, h, c);
    dgs_r3d_rect_fill(r, x + w - t, y, t, h, c);
}

void dgs_r3d_vignette_intox(DgsRenderer3D *r, float intox_0_1, float time_sec) {
    if (!r) return;
    float pulse = (intox_0_1 > 0.35f) ? (0.5f + 0.5f * sinf(time_sec * 3.2f)) * intox_0_1 : 0.0f;
    uint8_t top_a = (uint8_t)(40 + (int)(intox_0_1 * 90.0f + pulse * 30.0f));
    uint8_t bot_a = (uint8_t)(120 + (int)(intox_0_1 * 80.0f));
    DgsColor crimson = dgs_rgba((uint8_t)(30 + (int)(pulse * 70)), 6, 18, top_a);
    dgs_r3d_rect_fill(r, 0, 0, 1280, 44, crimson);
    DgsColor dark = dgs_rgba(8, 5, 12, bot_a);
    dgs_r3d_rect_fill(r, 0, 560, 1280, 160, dark);
}

void dgs_r3d_draw_sprite(DgsRenderer3D *r, const char *tex_stem, int x, int y, int w, int h, DgsColor tint) {
    if (!r || !tex_stem || !tex_stem[0]) return;
    int tid = load_or_find_tex(r, tex_stem);
    if (tid < 0) return;
    draw_2d_quad(r, (float)x, (float)y, (float)w, (float)h, tint, r->gpu_tex[tid].gl_id, 1);
}

void dgs_r3d_draw_sprite_fit(DgsRenderer3D *r, const char *tex_stem, int bx, int by, int bw, int bh, DgsColor tint) {
    if (!r || !tex_stem || !tex_stem[0] || bw <= 0 || bh <= 0) return;
    int tid = load_or_find_tex(r, tex_stem);
    if (tid < 0) return;
    int tw = r->gpu_tex[tid].w;
    int th = r->gpu_tex[tid].h;
    float dw = (float)bw;
    float dh = (float)bh;
    if (tw > 0 && th > 0) {
        float sar = (float)tw / (float)th;
        float dar = (float)bw / (float)bh;
        if (sar > dar) {
            dh = dw / sar;
        } else {
            dw = dh * sar;
        }
    }
    float dx = (float)bx + ((float)bw - dw) * 0.5f;
    float dy = (float)by + ((float)bh - dh) * 0.5f;
    draw_2d_quad(r, dx, dy, dw, dh, tint, r->gpu_tex[tid].gl_id, 1);
}

static uint32_t fnv1a_str(const char *s) {
    uint32_t h = 2166136261u;
    while (*s) {
        h ^= (uint8_t)(*s++);
        h *= 16777619u;
    }
    return h;
}

static const TextCacheSlot *get_or_render_text(DgsRenderer3D *r, int scale, DgsColor c, const char *utf8) {
    TTF_Font *font = (scale >= 3) ? r->font_lg : ((scale == 2) ? r->font_md : r->font_sm);
    if (!font) return NULL;

    uint32_t h = fnv1a_str(utf8);
    uint32_t pack = ((uint32_t)c.r << 24) | ((uint32_t)c.g << 16) | ((uint32_t)c.b << 8) | (uint32_t)c.a;
    int oldest_idx = 0;
    uint32_t oldest_time = 0xFFFFFFFFu;
    int free_idx = -1;

    for (int i = 0; i < MAX_TEXT_CACHE; i++) {
        TextCacheSlot *s = &r->text_cache[i];
        if (s->gl_id == 0) {
            if (free_idx < 0) free_idx = i;
            continue;
        }
        if (s->hash == h && s->scale == scale && s->rgba_pack == pack && strncmp(s->sample, utf8, 47) == 0) {
            s->last_used = r->frame_counter;
            return s;
        }
        if (s->last_used < oldest_time) {
            oldest_time = s->last_used;
            oldest_idx = i;
        }
    }

    int target = (free_idx >= 0) ? free_idx : oldest_idx;
    TextCacheSlot *dst = &r->text_cache[target];
    if (dst->gl_id) {
        glDeleteTextures(1, &dst->gl_id);
        dst->gl_id = 0;
    }

    SDL_Color fg = { c.r, c.g, c.b, c.a };
    SDL_Surface *surf = TTF_RenderUTF8_Blended(font, utf8, fg);
    if (!surf) return NULL;
    SDL_Surface *rgba = SDL_ConvertSurfaceFormat(surf, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(surf);
    if (!rgba) return NULL;

    GLuint tid = 0;
    glGenTextures(1, &tid);
    glBindTexture(GL_TEXTURE_2D, tid);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgba->w, rgba->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);

    dst->hash = h;
    dst->scale = scale;
    dst->rgba_pack = pack;
    snprintf(dst->sample, sizeof(dst->sample), "%s", utf8);
    dst->gl_id = tid;
    dst->w = rgba->w;
    dst->h = rgba->h;
    dst->last_used = r->frame_counter;
    SDL_FreeSurface(rgba);
    return dst;
}

void dgs_r3d_text(DgsRenderer3D *r, int x, int y, int scale, DgsColor c, const char *utf8) {
    if (!r || !utf8 || !utf8[0]) return;
    if (r->has_ttf) {
        const TextCacheSlot *s = get_or_render_text(r, scale, c, utf8);
        if (s && s->gl_id) {
            DgsColor white = dgs_rgba(255, 255, 255, c.a);
            draw_2d_quad(r, (float)x, (float)y, (float)s->w, (float)s->h, white, s->gl_id, 1);
            return;
        }
    }
    /* Bitmap 8x8 ASCII fallback if TTF unavailable */
    int ps = scale < 1 ? 1 : scale;
    int cx = x;
    while (*utf8) {
        uint8_t ch = (uint8_t)(*utf8++);
        const uint8_t *rows = dgs_font_glyph(ch);
        for (int row = 0; row < 8; ++row) {
            for (int col = 0; col < 8; ++col) {
                if (rows[row] & (1u << (7 - col))) {
                    dgs_r3d_rect_fill(r, cx + col * ps, y + row * ps, ps, ps, c);
                }
            }
        }
        cx += 8 * ps;
    }
}

int dgs_r3d_text_width(DgsRenderer3D *r, int scale, const char *utf8) {
    if (!utf8) return 0;
    if (r && r->has_ttf) {
        TTF_Font *font = (scale >= 3) ? r->font_lg : ((scale == 2) ? r->font_md : r->font_sm);
        int w = 0, h = 0;
        if (font && TTF_SizeUTF8(font, utf8, &w, &h) == 0) return w;
    }
    return (int)strlen(utf8) * 8 * (scale < 1 ? 1 : scale);
}

void dgs_r3d_text_center(DgsRenderer3D *r, int cx, int y, int scale, DgsColor c, const char *utf8) {
    int w = dgs_r3d_text_width(r, scale, utf8);
    dgs_r3d_text(r, cx - w / 2, y, scale, c, utf8);
}
