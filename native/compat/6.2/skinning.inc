// raylib 6.2's UpdateModelAnimationVertexBuffers assumes device buffers,
// shares normal scratch and inverts the same matrix at every influence.
// Only handle the validated, preallocated CPU staging meshes from bind_mesh.
static void rlb_compat_skin(const Skin *skin, const Matrix *palette)
{
    Matrix normals[JOINT_LIMIT];
    for (int i = 0; i < skin->bones; i++) normals[i] = MatrixTranspose(MatrixInvert(palette[i]));
    for (int i = 0; i < skin->count; i++) {
        const Mesh *mesh = skin->sources + i;
        for (int v = 0; v < mesh->vertexCount; v++) {
            Vector3 position = {0}, normal = {0};
            Vector3 rest = ((const Vector3 *)mesh->vertices)[v];
            Vector3 axis = ((const Vector3 *)mesh->normals)[v];
            for (int k = 4*v; k < 4*v + 4; k++) {
                float weight = mesh->boneWeights[k];
                if (!weight) continue;
                int bone = mesh->boneIndices[k];
                position = Vector3Add(position, Vector3Scale(Vector3Transform(rest, palette[bone]), weight));
                normal = Vector3Add(normal, Vector3Scale(Vector3Transform(axis, normals[bone]), weight));
            }
            ((Vector3 *)mesh->animVertices)[v] = position;
            ((Vector3 *)mesh->animNormals)[v] = normal;
        }
    }
}
