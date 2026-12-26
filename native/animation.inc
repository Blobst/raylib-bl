enum { JOINT_LIMIT = 256, KEY_LIMIT = 1048576, NAME_LIMIT = 1024 };

typedef struct {
    char *name;
    int parent;
    Transform rest;
    Matrix ancestors, inverse;
} Joint;

typedef struct {
    int joint;
    cgltf_animation_path_type path;
    cgltf_interpolation_type mode;
    size_t count;
    float *times;
    Vector4 *values;
} Track;

typedef struct { char *name; float seconds; size_t count; Track *tracks; } Clip;
typedef struct {
    void *group;
    Joint *joints;
    Clip *clips;
    size_t bones, count;
} NativeAnimations;

typedef struct {
    int count, bones, order[JOINT_LIMIT];
    Mesh *sources, **targets;
    Matrix current[JOINT_LIMIT], staged[JOINT_LIMIT];
} Skin;

typedef struct { void *group; Skin *skin; } NativeSkin;
typedef struct { size_t placement; Mesh *mesh; } SkinBinding;
typedef struct { size_t first, second; float a, b, amount; int rest; } NativePose;

_Static_assert(sizeof(NativeAnimations) == 40 && offsetof(NativeAnimations, bones) == 24 &&
               offsetof(NativeAnimations, count) == 32 && sizeof(NativeSkin) == 16 &&
               sizeof(SkinBinding) == 16 && offsetof(SkinBinding, mesh) == 8 &&
               sizeof(NativePose) == 32 && offsetof(NativePose, a) == 16 && offsetof(NativePose, rest) == 28,
               "check animation descriptors");

static bool joint_matrix(Matrix m)
{
    if (m.m3 != 0 || m.m7 != 0 || m.m11 != 0 || m.m15 != 1 || !finite_values((float *)&m, 16)) return false;
    float determinant = MatrixDeterminant(m);
    if (!isfinite(determinant) || determinant == 0) return false;
    Matrix inverse = MatrixInvert(m);
    return finite_values((float *)&inverse, 16);
}

static bool unit_rotation(Quaternion q)
{
    float length = QuaternionLength(q);
    return fabsf(length - 1) <= 0.001f;
}

static char *animation_name(const char *name)
{
    if (!name) return "";
    size_t n = strlen(name);
    if (n > NAME_LIMIT) return NULL;
    char *copy = RL_MALLOC(n + 1);
    memcpy(copy, name, n + 1);
    size_t decoded = cgltf_decode_string(copy);
    if (decoded != strlen(copy)) return NULL;
    return copy;
}

static int read_joints(const cgltf_data *data, int *indices, Joint *joints)
{
    cgltf_skin *skin = data->skins;
    cgltf_accessor *bind = skin->inverse_bind_matrices;
    if (bind && (bind->type != cgltf_type_mat4 || bind->component_type != cgltf_component_type_r_32f ||
        bind->normalized || bind->count != skin->joints_count)) return GLTF_INVALID;
    for (size_t i = 0; i < data->nodes_count; i++) indices[i] = -1;
    for (size_t i = 0; i < skin->joints_count; i++) {
        int *index = indices + (skin->joints[i] - data->nodes);
        if (*index >= 0) return GLTF_INVALID;
        *index = (int)i;
    }
    cgltf_node *root = skin->skeleton;
    for (size_t i = 0; i < skin->joints_count; i++) {
        cgltf_node *node = skin->joints[i];
        if (!scene_node(data, node)) return GLTF_INVALID;
        if (node->has_matrix) return GLTF_UNSUPPORTED;
        cgltf_node *ancestor = node;
        while (ancestor->parent && ancestor != root) ancestor = ancestor->parent;
        if (!root) root = ancestor;
        if (ancestor != root) return GLTF_INVALID;
        Joint *j = &joints[i];
        j->name = animation_name(node->name);
        if (!j->name) return GLTF_INVALID;
        memcpy(&j->rest.translation, node->translation, sizeof(Vector3));
        memcpy(&j->rest.scale, node->scale, sizeof(Vector3));
        memcpy(&j->rest.rotation, node->rotation, sizeof(Quaternion));
        if (!unit_rotation(j->rest.rotation)) return GLTF_INVALID;
        j->rest.rotation = QuaternionNormalize(j->rest.rotation);
        float m[16];
        cgltf_node_transform_local(node, m);
        if (!joint_matrix(gltf_matrix(m))) return GLTF_INVALID;
        j->parent = -1;
        j->ancestors = MatrixIdentity();
        for (ancestor = node->parent; ancestor; ancestor = ancestor->parent) {
            int parent = indices[ancestor - data->nodes];
            if (parent >= 0) { j->parent = parent; break; }
            cgltf_node_transform_local(ancestor, m);
            j->ancestors = MatrixMultiply(j->ancestors, gltf_matrix(m));
        }
        if (!joint_matrix(j->ancestors)) return GLTF_INVALID;
        j->inverse = MatrixIdentity();
        if (bind) {
            if (!cgltf_accessor_read_float(bind, i, m, 16)) return GLTF_INVALID;
            j->inverse = gltf_matrix(m);
            if (!joint_matrix(j->inverse)) return GLTF_INVALID;
        }
    }
    return 0;
}

static int read_track(Track *track, const cgltf_animation_sampler *sampler, size_t *remaining)
{
    const cgltf_accessor *times = sampler->input, *values = sampler->output;
    bool rotation = track->path == cgltf_animation_path_type_rotation;
    bool cubic = sampler->interpolation == cgltf_interpolation_type_cubic_spline;
    if (times->type != cgltf_type_scalar || times->component_type != cgltf_component_type_r_32f || times->normalized ||
        values->type != (rotation ? cgltf_type_vec4 : cgltf_type_vec3) || values->normalized ||
        values->component_type != cgltf_component_type_r_32f || values->count != times->count*(cubic ? 3 : 1) ||
        (cubic && times->count < 2)) return GLTF_INVALID;
    if (times->count > *remaining) return GLTF_SIZE;
    *remaining -= times->count;
    track->mode = sampler->interpolation;
    track->count = times->count;
    track->times = RL_MALLOC(times->count*sizeof(float));
    track->values = RL_CALLOC(values->count, sizeof(Vector4));
    for (size_t i = 0; i < times->count; i++) {
        float t;
        if (!cgltf_accessor_read_float(times, i, &t, 1) || !isfinite(t) || t < 0 ||
            (i && t <= track->times[i-1])) return GLTF_INVALID;
        track->times[i] = t;
    }
    for (size_t i = 0; i < values->count; i++) {
        Vector4 *v = &track->values[i];
        if (!cgltf_accessor_read_float(values, i, &v->x, 4) || !finite_values(&v->x, 4)) return GLTF_INVALID;
        if (cubic && i%3 != 1) continue;
        if (rotation) {
            if (!unit_rotation(*v)) return GLTF_INVALID;
            *v = QuaternionNormalize(*v);
        }
        if (track->path == cgltf_animation_path_type_scale && (!v->x || !v->y || !v->z)) return GLTF_INVALID;
    }
    return 0;
}

int rlb_gltf_animations(const NativeGltf *doc, NativeAnimations *out)
{
    cgltf_data *data = doc->data;
    if (!data->skins_count) { *out = (NativeAnimations){0}; return 0; }
    size_t bones = data->skins->joints_count;
    if (!bones) return GLTF_INVALID;
    if (bones > JOINT_LIMIT) return GLTF_SIZE;
    IMAGE_TRY(NULL);
    int indices[GLTF_LIMIT];
    Joint *joints = RL_CALLOC(bones, sizeof(Joint));
    int status = read_joints(data, indices, joints);
    if (status) return rlb_image_end(status, NULL);
    for (size_t i = 0; i < doc->count; i++) {
        cgltf_node *node = doc->placements[i].node;
        if (node->skin) continue;
        for (; node; node = node->parent) {
            if (indices[node - data->nodes] >= 0) return rlb_image_end(GLTF_UNSUPPORTED, NULL);
        }
    }
    size_t remaining = KEY_LIMIT;
    Clip *clips = RL_CALLOC(data->animations_count, sizeof(Clip));
    for (size_t i = 0; i < data->animations_count; i++) {
        cgltf_animation *anim = data->animations + i;
        Clip *clip = &clips[i];
        clip->name = animation_name(anim->name);
        clip->count = anim->channels_count;
        if (!clip->name || !clip->count || clip->count > bones*3) return rlb_image_end(GLTF_INVALID, NULL);
        clip->tracks = RL_CALLOC(clip->count, sizeof(Track));
        bool seen[JOINT_LIMIT][4] = {0};
        for (size_t k = 0; k < clip->count; k++) {
            cgltf_animation_channel *c = &anim->channels[k];
            if (!c->target_node || !c->target_path) return rlb_image_end(GLTF_INVALID, NULL);
            int index = indices[c->target_node - data->nodes];
            if (index < 0 || c->target_path == cgltf_animation_path_type_weights) return rlb_image_end(GLTF_UNSUPPORTED, NULL);
            if (seen[index][c->target_path]) return rlb_image_end(GLTF_INVALID, NULL);
            seen[index][c->target_path] = true;
            Track *track = &clip->tracks[k];
            track->joint = index;
            track->path = c->target_path;
            status = read_track(track, c->sampler, &remaining);
            if (status) return rlb_image_end(status, NULL);
            clip->seconds = fmaxf(clip->seconds, track->times[track->count-1]);
        }
    }
    *out = (NativeAnimations){rlb_group_commit(NULL), joints, clips, bones, data->animations_count};
    return 0;
}

void rlb_animations_close(const NativeAnimations *raw) { rlb_group_release(raw->group); }

size_t rlb_animation_name(const NativeAnimations *raw, size_t index, bool bone, unsigned char *out, size_t capacity)
{
    const char *name = bone ? raw->joints[index].name : raw->clips[index].name;
    size_t n = strlen(name);
    if (n <= capacity) memcpy(out, name, n);
    return n;
}

float rlb_animation_duration(const NativeAnimations *raw, size_t index) { return raw->clips[index].seconds; }

bool rlb_animations_match(const NativeAnimations *a, const NativeAnimations *b)
{
    if (!a->bones || a->bones != b->bones) return false;
    if (a->joints == b->joints) return true;
    for (size_t i = 0; i < a->bones; i++) {
        const Joint *x = a->joints + i, *y = b->joints + i;
        if (x->parent != y->parent || strcmp(x->name, y->name) || memcmp(&x->rest, &y->rest, sizeof(Transform)) ||
            memcmp(&x->ancestors, &y->ancestors, sizeof(Matrix)) || memcmp(&x->inverse, &y->inverse, sizeof(Matrix))) return false;
    }
    return true;
}

static bool unsigned_components(const cgltf_accessor *a)
{
    return a->component_type == cgltf_component_type_r_8u || a->component_type == cgltf_component_type_r_16u;
}

static int bind_mesh(const cgltf_primitive *p, int bones, Mesh *target, Mesh *source)
{
    const cgltf_accessor *ids = NULL, *weights = NULL;
    for (size_t i = 0; i < p->attributes_count; i++) {
        cgltf_attribute *a = &p->attributes[i];
        if (a->type != cgltf_attribute_type_joints && a->type != cgltf_attribute_type_weights) continue;
        if (a->index != 0) return GLTF_UNSUPPORTED;
        bool joints = a->type == cgltf_attribute_type_joints;
        const cgltf_accessor **slot = joints ? &ids : &weights;
        // cgltf's atoi also maps a missing or nonnumeric attribute suffix to zero.
        if (*slot || strcmp(a->name, joints ? "JOINTS_0" : "WEIGHTS_0")) return GLTF_INVALID;
        *slot = a->data;
    }
    size_t n = target->vertexCount;
    if (!ids || !weights || ids->type != cgltf_type_vec4 || weights->type != cgltf_type_vec4 ||
        ids->count != n || weights->count != n || !unsigned_components(ids) || ids->normalized ||
        !(weights->normalized ? unsigned_components(weights) : weights->component_type == cgltf_component_type_r_32f))
        return GLTF_INVALID;
    source->vertexCount = target->vertexCount;
    source->boneIndices = RL_MALLOC(4*n);
    source->boneWeights = RL_MALLOC(4*n*sizeof(float));
    for (size_t i = 0; i < n; i++) {
        cgltf_uint indices[4];
        float *w = source->boneWeights + 4*i;
        if (!cgltf_accessor_read_uint(ids, i, indices, 4) || !cgltf_accessor_read_float(weights, i, w, 4)) return GLTF_INVALID;
        float sum = 0;
        for (int k = 0; k < 4; k++) {
            if (indices[k] >= (unsigned)bones || !(w[k] >= 0 && w[k] <= 1)) return GLTF_INVALID;
            source->boneIndices[4*i+k] = (unsigned char)indices[k];
            sum += w[k];
        }
        if (!(sum > 0)) return GLTF_INVALID;
        for (int k = 0; k < 4; k++) w[k] /= sum;
    }
    size_t bytes = n*sizeof(Vector3);
    source->vertices = memcpy(RL_MALLOC(bytes), target->vertices, bytes);
    source->normals = memcpy(RL_MALLOC(bytes), target->normals, bytes);
    source->animVertices = RL_MALLOC(bytes);
    source->animNormals = RL_MALLOC(bytes);
    return 0;
}

static Vector3 xyz(Vector4 v) { return (Vector3){v.x, v.y, v.z}; }

static Vector4 sample_track(const Track *track, float time)
{
    size_t lo = 0, hi = track->count;
    while (lo + 1 < hi) {
        size_t mid = lo + (hi-lo)/2;
        if (track->times[mid] <= time) lo = mid;
        else hi = mid;
    }
    bool cubic = track->mode == cgltf_interpolation_type_cubic_spline;
    Vector4 *v = track->values + (cubic ? 3*lo + 1 : lo);
    if (hi == track->count || time <= track->times[lo] || track->mode == cgltf_interpolation_type_step) return *v;
    float span = track->times[hi] - track->times[lo];
    float t = (time - track->times[lo])/span;
    bool rotation = track->path == cgltf_animation_path_type_rotation;
    if (!cubic) return rotation ? QuaternionSlerp(v[0], v[1], t) : Vector4Lerp(v[0], v[1], t);
    Vector4 out = Vector4Scale(v[1], span), in = Vector4Scale(v[2], span);
    if (rotation) return QuaternionCubicHermiteSpline(v[0], out, v[3], in, t);
    Vector3 p = Vector3CubicHermite(xyz(v[0]), xyz(out), xyz(v[3]), xyz(in), t);
    return (Vector4){p.x, p.y, p.z, 0};
}

static void sample_clip(const NativeAnimations *raw, const Clip *clip, float time, Transform *pose)
{
    for (size_t i = 0; i < raw->bones; i++) pose[i] = raw->joints[i].rest;
    if (!clip) return;
    for (size_t i = 0; i < clip->count; i++) {
        Track *track = &clip->tracks[i];
        Transform *tr = &pose[track->joint];
        Vector4 v = sample_track(track, time);
        if (track->path == cgltf_animation_path_type_translation) tr->translation = xyz(v);
        else if (track->path == cgltf_animation_path_type_scale) tr->scale = xyz(v);
        else tr->rotation = v;
    }
}

static Matrix local_pose(Transform t)
{
    Matrix m = MatrixMultiply(MatrixScale(t.scale.x, t.scale.y, t.scale.z), QuaternionToMatrix(t.rotation));
    m.m12 = t.translation.x;
    m.m13 = t.translation.y;
    m.m14 = t.translation.z;
    return m;
}

#include "compat/6.2/skinning.inc"

bool rlb_pose_stage(NativeSkin *raw, const NativeAnimations *animations, const NativePose *pose)
{
    Skin *skin = raw->skin;
    Transform a[JOINT_LIMIT], b[JOINT_LIMIT];
    Matrix palette[JOINT_LIMIT];
    sample_clip(animations, pose->rest ? NULL : &animations->clips[pose->first], pose->a, a);
    if (pose->amount > 0) {
        sample_clip(animations, &animations->clips[pose->second], pose->b, b);
        for (int i = 0; i < skin->bones; i++) {
            if (pose->amount == 1) { a[i] = b[i]; continue; }
            if (!unit_rotation(a[i].rotation) || !unit_rotation(b[i].rotation)) return false;
            a[i].translation = Vector3Lerp(a[i].translation, b[i].translation, pose->amount);
            a[i].scale = Vector3Lerp(a[i].scale, b[i].scale, pose->amount);
            a[i].rotation = QuaternionSlerp(a[i].rotation, b[i].rotation, pose->amount);
        }
    }
    for (int i = 0; i < skin->bones; i++) {
        int index = skin->order[i];
        const Joint *joint = &animations->joints[index];
        if (!unit_rotation(a[index].rotation)) return false;
        Matrix m = MatrixMultiply(local_pose(a[index]), joint->ancestors);
        if (joint->parent >= 0) m = MatrixMultiply(m, skin->staged[joint->parent]);
        skin->staged[index] = m;
        palette[index] = MatrixMultiply(joint->inverse, m);
        if (!joint_matrix(palette[index])) return false;
    }
    rlb_compat_skin(skin, palette);
    for (int i = 0; i < skin->count; i++) {
        Mesh *mesh = skin->sources + i;
        if (!finite_values(mesh->animVertices, 3*mesh->vertexCount)) return false;
        for (int k = 0; k < mesh->vertexCount; k++) {
            Vector3 *n = (Vector3 *)mesh->animNormals + k;
            float length = Vector3Length(*n);
            if (!(length > 0) || !isfinite(length)) return false;
            *n = Vector3Scale(*n, 1.0f/length);
        }
    }
    return true;
}

void rlb_pose_commit(NativeSkin *raw)
{
    Skin *skin = raw->skin;
    memcpy(skin->current, skin->staged, skin->bones*sizeof(Matrix));
    for (int i = 0; i < skin->count; i++) {
        Mesh *source = skin->sources + i, *target = skin->targets[i];
        size_t bytes = source->vertexCount*sizeof(Vector3);
        memcpy(target->vertices, source->animVertices, bytes);
        memcpy(target->normals, source->animNormals, bytes);
    }
}

#if !defined(PLATFORM_MEMORY)
static void upload_pose(const Mesh *target, const float *positions, const float *normals)
{
    int bytes = target->vertexCount*sizeof(Vector3);
    UpdateMeshBuffer(*target, RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION, positions, bytes, 0);
    UpdateMeshBuffer(*target, RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL, normals, bytes, 0);
}
#endif

bool rlb_pose_upload(NativeSkin *raw)
{
#if !defined(PLATFORM_MEMORY)
    Skin *skin = raw->skin;
    rlDrawRenderBatchActive();
    rlb_texture_status();
    for (int i = 0; i < skin->count; i++) {
        Mesh *source = skin->sources + i;
        upload_pose(skin->targets[i], source->animVertices, source->animNormals);
        if (mesh_status()) {
            for (int j = 0; j <= i; j++) {
                Mesh *target = skin->targets[j];
                upload_pose(target, target->vertices, target->normals);
            }
            rlb_texture_status();
            return false;
        }
    }
#endif
    rlb_pose_commit(raw);
    return true;
}

int rlb_gltf_skin(const NativeGltf *doc, const NativeAnimations *animations, const SkinBinding *bindings,
                  size_t count, NativeSkin *out)
{
    if (!animations->bones) return count ? GLTF_INVALID : 0;
    if (!count) return GLTF_INVALID;
    IMAGE_TRY(NULL);
    Skin *skin = RL_CALLOC(1, sizeof(Skin));
    skin->bones = (int)animations->bones;
    skin->count = (int)count;
    skin->sources = RL_CALLOC(count, sizeof(Mesh));
    skin->targets = RL_MALLOC(count*sizeof(Mesh *));
    bool added[JOINT_LIMIT] = {0};
    for (int n = 0; n < skin->bones;) {
        int prior = n;
        for (int i = 0; i < skin->bones; i++) {
            int parent = animations->joints[i].parent;
            if (added[i] || (parent >= 0 && !added[parent])) continue;
            skin->order[n++] = i;
            added[i] = true;
        }
        if (prior == n) return rlb_image_end(GLTF_INVALID, NULL);
    }
    size_t remaining = MESH_LIMIT;
    for (size_t i = 0; i < count; i++) {
        Mesh *target = bindings[i].mesh;
        if ((size_t)target->vertexCount > remaining) return rlb_image_end(GLTF_SIZE, NULL);
        remaining -= target->vertexCount;
        skin->targets[i] = target;
        const cgltf_primitive *p = doc->placements[bindings[i].placement].primitive;
        int status = bind_mesh(p, skin->bones, target, skin->sources + i);
        if (status) return rlb_image_end(status, NULL);
    }
    NativeSkin result = {.skin = skin};
    if (!rlb_pose_stage(&result, animations, &(NativePose){.rest = 1})) return rlb_image_end(GLTF_INVALID, NULL);
    rlb_pose_commit(&result);
    result.group = rlb_group_commit(NULL);
    *out = result;
    return 0;
}

void rlb_skin_close(const NativeSkin *raw) { rlb_group_release(raw->group); }

int rlb_skin_bone(const NativeSkin *raw, const NativeAnimations *animations, size_t index, Matrix *posed, Matrix *inverse)
{
    *posed = raw->skin->current[index];
    *inverse = animations->joints[index].inverse;
    return animations->joints[index].parent;
}
