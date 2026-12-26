#include "raylib.h"
#include "measure.h"

#ifdef USE_ADAPTER
#include "shapes.h"
#include "spatial.h"
#endif

static const Rectangle target = { 64, 16, 128, 64 };
static const Vector2 vertices[] = { {64, 16}, {64, 80}, {192, 80}, {192, 16} };

static inline float next_x(float x)
{
    x += 1.0f;
    return x == 256.0f ? 0.0f : x;
}

static uint64_t circle_rect(uint64_t count)
{
    Vector2 center = { 0, 12 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_circle_rect_f32(center.x, center.y, 8.0f,
                                    target.x, target.y, target.width, target.height);
#else
        hits += CheckCollisionCircleRec(center, 8.0f, target);
#endif
        center.x = next_x(center.x);
    }
    return hits;
}

static uint64_t rect_intersection(uint64_t count)
{
    Rectangle rect = { 0, 24, 32, 32 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        Rectangle overlap;
#ifdef USE_ADAPTER
        rlb_rect_intersection_f32(rect.x, rect.y, rect.width, rect.height,
                                  target.x, target.y, target.width, target.height, &overlap);
#else
        overlap = GetCollisionRec(rect, target);
#endif
        hits += overlap.width >= 8.0f;
        rect.x = next_x(rect.x);
    }
    return hits;
}

static uint64_t point_polygon(uint64_t count)
{
    Vector2 point = { 0, 32 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_point_polygon_f32(point.x, point.y, vertices, 4);
#else
        hits += CheckCollisionPointPoly(point, vertices, 4);
#endif
        point.x = next_x(point.x);
    }
    return hits;
}

static const Vector2 center = { 128, 56 };
static const Vector2 left = { 64, 16 }, right = { 192, 16 }, tip = { 128, 80 };
static const Vector2 diagonal = { 192, 80 };
static const Vector2 barStart = { 96, 48 }, barEnd = { 176, 48 };

static uint64_t point_rect(uint64_t count)
{
    Vector2 point = { 0, 32 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_point_rect_f32(point.x, point.y, target.x, target.y, target.width, target.height);
#else
        hits += CheckCollisionPointRec(point, target);
#endif
        point.x = next_x(point.x);
    }
    return hits;
}

static uint64_t point_circle(uint64_t count)
{
    Vector2 point = { 0, 32 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_point_circle_f32(point.x, point.y, center.x, center.y, 40.0f);
#else
        hits += CheckCollisionPointCircle(point, center, 40.0f);
#endif
        point.x = next_x(point.x);
    }
    return hits;
}

static uint64_t point_triangle(uint64_t count)
{
    Vector2 point = { 0, 32 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_point_triangle_f32(point.x, point.y, left.x, left.y, right.x, right.y, tip.x, tip.y);
#else
        hits += CheckCollisionPointTriangle(point, left, right, tip);
#endif
        point.x = next_x(point.x);
    }
    return hits;
}

static uint64_t rects(uint64_t count)
{
    Rectangle rect = { 0, 24, 32, 32 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_rects_f32(rect.x, rect.y, rect.width, rect.height,
                              target.x, target.y, target.width, target.height);
#else
        hits += CheckCollisionRecs(rect, target);
#endif
        rect.x = next_x(rect.x);
    }
    return hits;
}

static uint64_t circles(uint64_t count)
{
    Vector2 moving = { 0, 26 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_circles_f32(moving.x, moving.y, 18.0f, center.x, center.y, 32.0f);
#else
        hits += CheckCollisionCircles(moving, 18.0f, center, 32.0f);
#endif
        moving.x = next_x(moving.x);
    }
    return hits;
}

static uint64_t segments(uint64_t count)
{
    Vector2 start = { 0, 16 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        Vector2 crossing;
#ifdef USE_ADAPTER
        bool found = rlb_segments_f32(start.x, start.y, tip.x, tip.y,
                                      barStart.x, barStart.y, barEnd.x, barEnd.y, &crossing);
#else
        bool found = CheckCollisionLines(start, tip, barStart, barEnd, &crossing);
#endif
        hits += found && crossing.x >= 128.0f;
        start.x = next_x(start.x);
    }
    return hits;
}

static uint64_t point_segment(uint64_t count)
{
    Vector2 point = { 0, 32 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_point_segment_f32(point.x, point.y, left.x, left.y, diagonal.x, diagonal.y, 5);
#else
        hits += CheckCollisionPointLine(point, left, diagonal, 5);
#endif
        point.x = next_x(point.x);
    }
    return hits;
}

static uint64_t circle_segment(uint64_t count)
{
    Vector2 moving = { 0, 22 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_circle_segment_f32(moving.x, moving.y, 10.0f, left.x, left.y, right.x, right.y);
#else
        hits += CheckCollisionCircleLine(moving, 10.0f, left, right);
#endif
        moving.x = next_x(moving.x);
    }
    return hits;
}

static const BoundingBox fixed_box = { { 64, 16, -8 }, { 192, 80, 6 } };

static uint64_t spheres(uint64_t count)
{
    Vector3 moving = { 0, 28, 6 };
    const Vector3 other = { 128, 40, -10 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_spheres_f32(moving.x, moving.y, moving.z, 9, other.x, other.y, other.z, 16);
#else
        hits += CheckCollisionSpheres(moving, 9, other, 16);
#endif
        moving.x = next_x(moving.x);
    }
    return hits;
}

static uint64_t boxes(uint64_t count)
{
    BoundingBox moving = { { 0, 24, -3 }, { 16, 44, 2 } };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_boxes_f32(moving.min.x, moving.min.y, moving.min.z,
                              moving.max.x, moving.max.y, moving.max.z, &fixed_box);
#else
        hits += CheckCollisionBoxes(moving, fixed_box);
#endif
        moving.min.x = next_x(moving.min.x);
        moving.max.x = moving.min.x + 16;
    }
    return hits;
}

static uint64_t box_sphere(uint64_t count)
{
    Vector3 moving = { 0, 13, 10 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        hits += rlb_box_sphere(&fixed_box, moving.x, moving.y, moving.z, 13);
#else
        hits += CheckCollisionBoxSphere(fixed_box, moving, 13);
#endif
        moving.x = next_x(moving.x);
    }
    return hits;
}

static uint64_t ray_box(uint64_t count)
{
    Ray ray = { { 0, 24, 14 }, { 2.0f/3, 1.0f/3, -2.0f/3 } };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        RayHit hit;
        hits += rlb_ray_box(&ray, &fixed_box, &hit) && hit.distance == 12;
#else
        RayCollision hit = GetRayCollisionBox(ray, fixed_box);
        hits += hit.hit && hit.distance == 12;
#endif
        ray.position.x = next_x(ray.position.x);
    }
    return hits;
}

static uint64_t ray_mesh(uint64_t count)
{
    float points[] = { -64, 0, -32, 64, 0, -32, -64, 0, 32, 64, 0, 32 };
    unsigned short faces[] = { 2, 1, 0, 2, 3, 1 };
    Mesh mesh = { .vertexCount = 4, .triangleCount = 2, .vertices = points, .indices = faces };
    const Matrix transform = { .m0 = 1, .m5 = 1, .m10 = 1, .m15 = 1, .m12 = 128, .m13 = 6 };
#ifdef USE_ADAPTER
    const NativeMesh raw = { .mesh = &mesh, .vertices = 4, .triangles = 2, .indexed = 1 };
#endif
    Ray ray = { { 0, 18, 8 }, { 0, -1, 0 } };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
#ifdef USE_ADAPTER
        RayHit hit;
        hits += rlb_mesh_hit(&ray, &raw, &transform, &hit) && hit.distance == 12;
#else
        RayCollision hit = GetRayCollisionMesh(ray, mesh, transform);
        hits += hit.hit && hit.distance == 12;
#endif
        ray.position.x = next_x(ray.position.x);
    }
    return hits;
}

int main(void)
{
    measure("circle_rect", circle_rect);
    measure("rect_intersection", rect_intersection);
    measure("point_polygon", point_polygon);
    measure("point_rect", point_rect);
    measure("point_circle", point_circle);
    measure("point_triangle", point_triangle);
    measure("rects", rects);
    measure("circles", circles);
    measure("segments", segments);
    measure("point_segment", point_segment);
    measure("circle_segment", circle_segment);
    measure("spheres", spheres);
    measure("boxes", boxes);
    measure("box_sphere", box_sphere);
    measure("ray_box", ray_box);
    measure("ray_mesh", ray_mesh);
    return 0;
}
