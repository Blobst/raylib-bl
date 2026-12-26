// RL-43: adapted from raylib 6.2 GetRayCollisionBox (zlib). A miss can reach
// an undefined normal cast before the caller can check the hit flag.
static RayCollision rlb_compat_ray_box(Ray ray, BoundingBox box)
{
    bool inside = ray.position.x > box.min.x && ray.position.x < box.max.x &&
                  ray.position.y > box.min.y && ray.position.y < box.max.y &&
                  ray.position.z > box.min.z && ray.position.z < box.max.z;
    if (inside) ray.direction = Vector3Negate(ray.direction);
    const float origin[] = { ray.position.x, ray.position.y, ray.position.z };
    const float direction[] = { ray.direction.x, ray.direction.y, ray.direction.z };
    const float low[] = { box.min.x, box.min.y, box.min.z };
    const float high[] = { box.max.x, box.max.y, box.max.z };
    float enter = -INFINITY, leave = INFINITY;
    for (int i = 0; i < 3; ++i) {
        if (direction[i] == 0) {
            if (origin[i] < low[i] || origin[i] > high[i]) return (RayCollision){0};
            continue;
        }
        float a = (low[i] - origin[i])/direction[i];
        float b = (high[i] - origin[i])/direction[i];
        enter = fmaxf(enter, fminf(a, b));
        leave = fminf(leave, fmaxf(a, b));
    }
    if (leave < 0 || enter > leave || !isfinite(enter)) return (RayCollision){0};
    float t = inside ? enter : fmaxf(0, enter);
    Vector3 point = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    Vector3 offset = Vector3Subtract(point, Vector3Lerp(box.min, box.max, 0.5f));
    Vector3 n = Vector3Divide(Vector3Scale(offset, 2.01f), Vector3Subtract(box.max, box.min));
    Vector3 normal = Vector3Normalize((Vector3){ truncf(n.x), truncf(n.y), truncf(n.z) });
    return (RayCollision){ true, inside ? -t : t, point, inside ? Vector3Negate(normal) : normal };
}
