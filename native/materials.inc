typedef struct { Shader shader; Texture maps[11]; Color tint; } NativeMaterial;
_Static_assert(sizeof(NativeMaterial) == 240 && _Alignof(NativeMaterial) == 8 &&
               offsetof(NativeMaterial, maps) == 16 && offsetof(NativeMaterial, tint) == 236, "check NativeMaterial");
_Static_assert(MATERIAL_MAP_DIFFUSE == 0 && MATERIAL_MAP_SPECULAR == 1 && MATERIAL_MAP_NORMAL == 2 &&
               MATERIAL_MAP_ROUGHNESS == 3 && MATERIAL_MAP_OCCLUSION == 4 && MATERIAL_MAP_EMISSION == 5 &&
               MATERIAL_MAP_HEIGHT == 6 && MATERIAL_MAP_CUBEMAP == 7 && MATERIAL_MAP_IRRADIANCE == 8 &&
               MATERIAL_MAP_PREFILTER == 9 && MATERIAL_MAP_BRDF == 10 && MAX_MATERIAL_MAPS >= 11 &&
               SHADER_LOC_MAP_DIFFUSE + 10 == SHADER_LOC_MAP_BRDF && SHADER_LOC_MAP_BRDF < RL_MAX_SHADER_LOCATIONS,
               "check material slots");

int rlb_mesh_instances(const NativeMesh *raw, const Matrix *transforms, size_t count, const NativeMaterial *surface)
{
    if (!count) return IMG_OK;
    if (count > MESH_LIMIT) return IMG_LIMIT;
    if (!finite_values((const float *)transforms, count*16)) return MAT_TRANSFORM;
    rlDrawRenderBatchActive();
    rlb_texture_status();
    Shader shader = rlb_mesh_shader();
    if (surface->shader.id) shader = surface->shader;
#if !defined(PLATFORM_MEMORY)
    int locations[RL_MAX_SHADER_LOCATIONS];
    memcpy(locations, shader.locs, sizeof(locations));
    shader.locs = locations;
#endif
    // UnloadMaterial frees borrowed textures and programs. Keep maps on the stack instead.
    MaterialMap maps[MAX_MATERIAL_MAPS] = {0};
    Material material = { .shader = shader, .maps = maps };
    maps[MATERIAL_MAP_DIFFUSE].color = surface->tint;
    maps[MATERIAL_MAP_DIFFUSE].texture = (Texture){.id = rlGetTextureIdDefault()};
    maps[MATERIAL_MAP_SPECULAR].color = WHITE;
    for (int i = 0; i <= MATERIAL_MAP_BRDF; i++) {
        if (surface->maps[i].id) SetMaterialTexture(&material, i, surface->maps[i]);
    }
    bool instanced = false;
    int previous[MAX_MATERIAL_MAPS] = {0};
    int status = rlb_material_prepare(&material, previous, &instanced);
    if (status) return status;
    mesh_attributes(raw);
#if !defined(PLATFORM_MEMORY)
    if (instanced) {
        rlb_instance_error = IMG_OK;
        DrawMeshInstanced(*raw->mesh, material, transforms, (int)count);
        status = rlb_instance_error;
    }
#endif
    if (!instanced) {
        for (size_t i = 0; i < count; i++) DrawMesh(*raw->mesh, material, transforms[i]);
    }
    rlb_material_restore(&material, previous);
    int device = mesh_status();
    return status ? status : device;
}
