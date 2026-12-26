#include "images.h"
#include "textures.h"
#include "spatial.h"
#include "config.h"

// rmodels and par_shapes write through unchecked allocations. Use the guard for CPU generation,
// glTF parsing, tangent calculation and text exports, never GPU or logging callbacks.
#undef RL_MALLOC
#undef RL_CALLOC
#undef RL_REALLOC
#undef RL_FREE
#undef TRACELOG
#define RL_MALLOC(n) rlb_image_alloc(1, n, false)
#define RL_CALLOC(n, size) rlb_image_alloc(n, size, true)
#define RL_REALLOC rlb_image_realloc
#define RL_FREE rlb_image_free
#define TRACELOG(level, ...) do { if (!rlb_image_active()) TraceLog(level, __VA_ARGS__); } while (0)
enum { MESH_LIMIT = 1048576, MESH_DEVICE = 11, MESH_TOPOLOGY, MESH_NONFINITE };
static int mesh_status(void);
#if !defined(PLATFORM_MEMORY)
#include "rlgl.h"
#include "compat/6.2/instances.inc"
#endif
#define SaveFileText rlb_capture_text
#define IsFileExtension rlb_export_extension
#define GetFileNameWithoutExt(name) (rlb_image_active() ? (name) : GetFileNameWithoutExt(name))
#include "rmodels.c"

Shader rlb_mesh_shader(void);

typedef struct { Vector3 position, normal; Vector2 uv; } MeshVertex;
typedef struct { int a, b, c; } MeshTriangle;

_Static_assert(sizeof(NativeMesh) == 40 && offsetof(NativeMesh, group) == 8 && offsetof(NativeMesh, tangents) == 16 &&
               offsetof(NativeMesh, vertices) == 24 && offsetof(NativeMesh, triangles) == 28 &&
               offsetof(NativeMesh, indexed) == 32, "check NativeMesh");
_Static_assert(sizeof(MeshVertex) == 32 && offsetof(MeshVertex, normal) == 12 && offsetof(MeshVertex, uv) == 24 &&
               sizeof(MeshTriangle) == 12 && offsetof(MeshTriangle, c) == 8 && sizeof(Vector4) == 16 &&
               offsetof(Vector4, w) == 12, "check vertex layouts");
_Static_assert(RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION == 0 && RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD == 1 &&
               RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL == 2 && RL_DEFAULT_SHADER_ATTRIB_LOCATION_INDICES < MAX_MESH_VERTEX_BUFFERS,
               "check buffer indices");

enum { POLYGON, PLANE, CUBE, SPHERE, HEMISPHERE, CYLINDER, CONE, TORUS, KNOT };

static bool finite_values(const float *data, size_t count)
{
    for (size_t i = 0; i < count; i++) if (!isfinite(data[i])) return false;
    return true;
}

static int commit_mesh(Mesh value, NativeMesh *out)
{
    if (value.vertexCount < 3 || value.triangleCount < 1) return rlb_image_end(MESH_TOPOLOGY, NULL);
    if (!finite_values(value.vertices, 3*value.vertexCount) || !finite_values(value.normals, 3*value.vertexCount) ||
        !finite_values(value.texcoords, 2*value.vertexCount)) return rlb_image_end(MESH_NONFINITE, NULL);
    Mesh *mesh = RL_MALLOC(sizeof(Mesh));
    *mesh = value;
    *out = (NativeMesh){mesh, rlb_group_commit(NULL), NULL, value.vertexCount, value.triangleCount, value.indices != NULL};
    return IMG_OK;
}

int rlb_mesh_generate(int kind, float x, float y, float z, int u, int v, NativeMesh *out)
{
    if (!isfinite(x) || !isfinite(y) || !isfinite(z)) return MESH_NONFINITE;
    if (x <= 0 || y <= 0 || z <= 0) return IMG_SIZE;
    if (kind == PLANE) {
        if (u < 1 || v < 1) return IMG_SIZE;
        if ((1LL + u)*(1LL + v) > 65536) return IMG_LIMIT;
    } else if (kind != CUBE) {
        if (u < 3 || v < 3) return IMG_SIZE;
        // par_shapes stores both indices and one-based weld bins in uint16_t.
        if (kind == POLYGON) {
            if (u > MESH_LIMIT/3) return IMG_LIMIT;
        } else if (kind == CYLINDER || kind == CONE) {
            if ((1LL + u)*(kind == CYLINDER ? 11 : 10) > UINT16_MAX) return IMG_LIMIT;
        } else if ((1LL + u)*(1LL + v) > UINT16_MAX) return IMG_LIMIT;
    }
    IMAGE_TRY(NULL);
    switch (kind) {
        case POLYGON: return commit_mesh(GenMeshPoly(u, x), out);
        case PLANE: return commit_mesh(GenMeshPlane(x, y, u, v), out);
        case CUBE: return commit_mesh(GenMeshCube(x, y, z), out);
        case SPHERE: return commit_mesh(GenMeshSphere(x, u, v), out);
        case HEMISPHERE:
            // Match GenMeshSphere. The default area threshold can discard every face
            // of a dense hemisphere unless a sphere was generated first.
            par_shapes_set_epsilon_degenerate_sphere(0.0f);
            return commit_mesh(GenMeshHemiSphere(x, u, v), out);
        case CYLINDER: return commit_mesh(GenMeshCylinder(x, y, u), out);
        case CONE: return commit_mesh(GenMeshCone(x, y, u), out);
        case TORUS: return commit_mesh(GenMeshTorus(x, y, u, v), out);
        case KNOT: return commit_mesh(GenMeshKnot(x, y, u, v), out);
        default: return rlb_image_end(IMG_ARGUMENT, NULL);
    }
}

int rlb_mesh_map(const Image *image, const Vector3 *size, bool cubic, NativeMesh *out)
{
    if (!isfinite(size->x) || !isfinite(size->y) || !isfinite(size->z)) return MESH_NONFINITE;
    if (size->x <= 0 || size->y <= 0 || size->z <= 0) return IMG_SIZE;
    if (cubic) {
        if (image->width*image->height > MESH_LIMIT/36) return IMG_LIMIT;
    } else {
        if (image->width < 2 || image->height < 2) return IMG_SIZE;
        if ((image->width - 1)*(image->height - 1) > MESH_LIMIT/6) return IMG_LIMIT;
    }
    IMAGE_TRY(NULL);
    return commit_mesh(cubic ? GenMeshCubicmap(*image, *size) : GenMeshHeightmap(*image, *size), out);
}

int rlb_mesh_create(const MeshVertex *vertices, size_t count, const unsigned short *indices, size_t length, NativeMesh *out)
{
    if (count > MESH_LIMIT || length > 3*MESH_LIMIT || (length && count > 65536)) return IMG_LIMIT;
    if (count < 3 || (length ? length : count)%3) return MESH_TOPOLOGY;
    for (size_t i = 0; i < length; i++) if (indices[i] >= count) return IMG_BOUNDS;
    IMAGE_TRY(NULL);
    Mesh value = { .vertexCount = (int)count, .triangleCount = (int)(length ? length : count)/3 };
    value.vertices = RL_MALLOC(count*sizeof(Vector3));
    value.normals = RL_MALLOC(count*sizeof(Vector3));
    value.texcoords = RL_MALLOC(count*sizeof(Vector2));
    for (size_t i = 0; i < count; i++) {
        memcpy(value.vertices + i*3, &vertices[i].position, sizeof(Vector3));
        memcpy(value.normals + i*3, &vertices[i].normal, sizeof(Vector3));
        memcpy(value.texcoords + i*2, &vertices[i].uv, sizeof(Vector2));
    }
    if (length) {
        value.indices = RL_MALLOC(length*sizeof(*indices));
        memcpy(value.indices, indices, length*sizeof(*indices));
    }
    return commit_mesh(value, out);
}

void rlb_mesh_close(const NativeMesh *raw)
{
    rlb_group_release(raw->tangents);
    rlb_group_release(raw->group);
}

void rlb_mesh_vertex(const NativeMesh *raw, int i, MeshVertex *out)
{
    memcpy(&out->position, raw->mesh->vertices + 3*i, sizeof(Vector3));
    memcpy(&out->normal, raw->mesh->normals + 3*i, sizeof(Vector3));
    memcpy(&out->uv, raw->mesh->texcoords + 2*i, sizeof(Vector2));
}

void rlb_mesh_triangle(const NativeMesh *raw, int i, MeshTriangle *out)
{
    int start = 3*i;
    const unsigned short *indices = raw->mesh->indices;
    *out = indices ? (MeshTriangle){indices[start], indices[start+1], indices[start+2]} :
                     (MeshTriangle){start, start+1, start+2};
}

void rlb_mesh_bounds(const NativeMesh *raw, BoundingBox *out) { *out = GetMeshBoundingBox(*raw->mesh); }

int rlb_mesh_tangents(NativeMesh *raw)
{
    if (raw->tangents) return IMG_OK;
    IMAGE_TRY(NULL);
    Mesh copy = *raw->mesh;
    GenMeshTangents(&copy);
    if (!finite_values(copy.tangents, 4*copy.vertexCount)) return rlb_image_end(MESH_NONFINITE, NULL);
    raw->tangents = rlb_group_commit(NULL);
    raw->mesh->tangents = copy.tangents;
    return IMG_OK;
}

void rlb_mesh_tangent(const NativeMesh *raw, int i, Vector4 *out)
{
    memcpy(out, raw->mesh->tangents + 4*i, sizeof(*out));
}

void rlb_mesh_detach(NativeMesh *raw)
{
    // UnloadMesh otherwise frees the guarded CPU arrays with ordinary free().
    Mesh *mesh = raw->mesh;
    rlDrawRenderBatchActive();
    UnloadMesh((Mesh){.vaoId = mesh->vaoId, .vboId = mesh->vboId});
    mesh->vaoId = 0;
    mesh->vboId = NULL;
}

static int mesh_status(void)
{
    int status = rlb_texture_status();
    return status == TEX_OK ? IMG_OK : status == TEX_ALLOCATION ? IMG_MEMORY : MESH_DEVICE;
}

int rlb_mesh_upload(NativeMesh *raw, bool dynamic)
{
    Mesh *mesh = raw->mesh;
    rlDrawRenderBatchActive();
    rlb_texture_status();
    UploadMesh(mesh, dynamic);
    int status = mesh_status();
    if (!mesh->vboId) return IMG_MEMORY;
#if !defined(PLATFORM_MEMORY)
    if (!status && (!mesh->vaoId || !mesh->vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION] ||
        !mesh->vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL] || !mesh->vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD] ||
        (mesh->indices && !mesh->vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_INDICES]) ||
        (mesh->tangents && !mesh->vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_TANGENT]))) status = MESH_DEVICE;
#endif
    if (status) rlb_mesh_detach(raw);
    return status;
}

static int edit_mesh(NativeMesh *raw, int attribute, int first, const float *values, size_t count)
{
    Mesh *mesh = raw->mesh;
    if (first < 0 || first > mesh->vertexCount || count > (size_t)(mesh->vertexCount - first)) return IMG_BOUNDS;
    if (!count) return IMG_OK;
    int width = attribute == RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD ? 2 : 3;
    if (!finite_values(values, width*count)) return MESH_NONFINITE;
    float *array = attribute == 0 ? mesh->vertices : attribute == 1 ? mesh->texcoords : mesh->normals;
#if !defined(PLATFORM_MEMORY)
    if (mesh->vboId) {
        rlDrawRenderBatchActive();
        rlb_texture_status();
        UpdateMeshBuffer(*mesh, attribute, values, count*width*sizeof(float), first*width*sizeof(float));
        int status = mesh_status();
        if (status) return status;
        if (mesh->tangents) {
            int slot = RL_DEFAULT_SHADER_ATTRIB_LOCATION_TANGENT;
            rlEnableVertexArray(mesh->vaoId);
            rlDisableVertexAttribute(slot);
            rlDisableVertexArray();
            rlUnloadVertexBuffer(mesh->vboId[slot]);
            mesh->vboId[slot] = 0;
        }
    }
#endif
    memcpy(array + first*width, values, count*width*sizeof(float));
    rlb_group_release(raw->tangents);
    raw->tangents = NULL;
    mesh->tangents = NULL;
    return IMG_OK;
}

int rlb_mesh_vectors(NativeMesh *raw, bool normals, int first, const Vector3 *data, size_t count)
{
    return edit_mesh(raw, normals ? 2 : 0, first, (const float *)data, count);
}

int rlb_mesh_uvs(NativeMesh *raw, int first, const Vector2 *data, size_t count)
{
    return edit_mesh(raw, 1, first, (const float *)data, count);
}

static void mesh_attributes(const NativeMesh *raw)
{
#if !defined(PLATFORM_MEMORY)
    // Constant attributes are context state, not part of the mesh VAO.
    const float white[] = {1, 1, 1, 1};
    rlSetVertexAttributeDefault(RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR, white, SHADER_ATTRIB_VEC4, 4);
    if (!raw->mesh->tangents) {
        const float fallback[] = {1, 0, 0, 1};
        rlSetVertexAttributeDefault(RL_DEFAULT_SHADER_ATTRIB_LOCATION_TANGENT, fallback, SHADER_ATTRIB_VEC4, 4);
    }
#endif
}

void rlb_mesh_draw(const NativeMesh *raw, const Matrix *transform, const Texture *texture, const Color *tint)
{
    rlDrawRenderBatchActive();
    MaterialMap maps[MAX_MATERIAL_MAPS] = {0};
    maps[MATERIAL_MAP_DIFFUSE].texture = texture->id ? *texture : (Texture){.id = rlGetTextureIdDefault()};
    maps[MATERIAL_MAP_DIFFUSE].color = *tint;
    Material material = { .shader = rlb_mesh_shader(), .maps = maps };
    mesh_attributes(raw);
    DrawMesh(*raw->mesh, material, *transform);
}

#include "materials.inc"

bool rlb_model_bounds(const NativeMesh *raw, const Matrix *matrix, bool first, BoundingBox *box)
{
    // GetModelBoundingBox transforms only two opposite corners, which fails for rotations.
    if (!finite_values((const float *)matrix, 16)) return false;
    for (int i = 0; i < raw->vertices; i++) {
        Vector3 v;
        memcpy(&v, raw->mesh->vertices + 3*i, sizeof(v));
        v = Vector3Transform(v, *matrix);
        if (!finite_values((const float *)&v, 3)) return false;
        if (first && i == 0) box->min = box->max = v;
        else {
            box->min = Vector3Min(box->min, v);
            box->max = Vector3Max(box->max, v);
        }
    }
    return true;
}

int rlb_model_part(const NativeMesh *raw, const Matrix *m, const NativeMaterial *surface, bool double_sided)
{
    // A reflected placement reverses triangle winding. DrawMesh otherwise culls its front faces.
    const double a = m->m0, b = m->m4, c = m->m8, d = m->m1, e = m->m5, f = m->m9;
    const double g = m->m2, h = m->m6, i = m->m10;
    bool reflected = a*(e*i - f*h) - b*(d*i - f*g) + c*(d*h - e*g) < 0;
    if (double_sided || reflected) {
        rlDrawRenderBatchActive();
        if (double_sided) rlDisableBackfaceCulling();
        else rlSetCullFace(RL_CULL_FACE_FRONT);
    }
    int status = rlb_mesh_instances(raw, m, 1, surface);
    if (double_sided) rlEnableBackfaceCulling();
    else if (reflected) rlSetCullFace(RL_CULL_FACE_BACK);
    return status;
}

void rlb_model_wire(bool enabled)
{
    rlDrawRenderBatchActive();
    if (enabled) rlEnableWireMode();
    else rlDisableWireMode();
}

#include "gltf.inc"
#include "animation.inc"
