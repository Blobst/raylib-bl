#ifndef RLB_SPATIAL_H
#define RLB_SPATIAL_H

#include "raylib.h"

typedef struct {
    Mesh *mesh;
    void *group, *tangents;
    int vertices, triangles, indexed;
} NativeMesh;

typedef struct { float distance; Vector3 point, normal; } RayHit;

bool rlb_spheres_f32(float ax, float ay, float az, float ar, float bx, float by, float bz, float br);
bool rlb_boxes_f32(float x, float y, float z, float max_x, float max_y, float max_z, const BoundingBox *b);
bool rlb_box_sphere(const BoundingBox *box, float x, float y, float z, float radius);
bool rlb_mesh_hit(const Ray *ray, const NativeMesh *raw, const Matrix *transform, RayHit *out);
bool rlb_ray_box(const Ray *ray, const BoundingBox *box, RayHit *out);
bool rlb_ray_sphere(const Ray *ray, float x, float y, float z, float radius, RayHit *out);
bool rlb_ray_triangle(const Ray *ray, const Vector3 *a, const Vector3 *b, const Vector3 *c, RayHit *out);
bool rlb_ray_quad(const Ray *ray, const Vector3 *a, const Vector3 *b, const Vector3 *c, const Vector3 *d, RayHit *out);
void rlb_cube(const Vector3 *position, const Vector3 *size, const Color *color);

#endif
