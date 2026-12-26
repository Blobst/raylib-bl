// DrawMeshInstanced has no status return. Check before writing staging
// memory or binding attributes; the owning draw consumes the error once.
static int rlb_instance_error;

static bool rlb_instances_ready(unsigned int buffer)
{
    rlb_instance_error = mesh_status();
    if (!rlb_instance_error && buffer) return true;
    if (!rlb_instance_error) rlb_instance_error = MESH_DEVICE;
    rlDisableVertexBuffer();
    rlDisableVertexArray();
    rlDisableShader();
    rlUnloadVertexBuffer(buffer);
    return false;
}

// raylib 6.2 leaves instance divisors on the mesh VAO. Clear and detach
// while it is still bound, before any subsequent non-instanced draw.
static void rlb_instances_release(Shader shader, unsigned int buffer)
{
    int location = shader.locs[SHADER_LOC_VERTEX_INSTANCETRANSFORM];
    if (location != -1) {
        for (int i = 0; i < 4; ++i) {
            rlDisableVertexAttribute(location + i);
            rlSetVertexAttributeDivisor(location + i, 0);
        }
    }
    rlUnloadVertexBuffer(buffer);
}
