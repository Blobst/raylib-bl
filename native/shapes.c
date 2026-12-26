#include "shapes.h"
#include <stddef.h>

_Static_assert(sizeof(Rectangle) == 16 && _Alignof(Rectangle) == 4 &&
               offsetof(Rectangle, x) == 0 && offsetof(Rectangle, y) == 4 &&
               offsetof(Rectangle, width) == 8 && offsetof(Rectangle, height) == 12,
               "unexpected Rectangle");

void rlb_pixel(const Vector2 *position, const Color *color)
{
    DrawPixelV(*position, *color);
}

void rlb_line(const Vector2 *start, const Vector2 *end, const Color *color)
{
    DrawLineV(*start, *end, *color);
}

void rlb_thick_line_f32(float sx, float sy, float ex, float ey, float thickness, const Color *color)
{
    DrawLineEx((Vector2){ sx, sy }, (Vector2){ ex, ey }, thickness, *color);
}

void rlb_line_strip(const Vector2 *points, int count, const Color *color)
{
    DrawLineStrip(points, count, *color);
}

void rlb_circle(const Vector2 *center, float radius, const Color *color)
{
    DrawCircleV(*center, radius, *color);
}

void rlb_circle_outline(const Vector2 *center, float radius, const Color *color)
{
    DrawCircleLinesV(*center, radius, *color);
}

void rlb_ellipse(const Vector2 *center, float radius_x, float radius_y, const Color *color)
{
    DrawEllipseV(*center, radius_x, radius_y, *color);
}

void rlb_ellipse_outline(const Vector2 *center, float radius_x, float radius_y, const Color *color)
{
    DrawEllipseLinesV(*center, radius_x, radius_y, *color);
}

void rlb_rectangle(const Rectangle *rect, const Color *color)
{
    DrawRectangleRec(*rect, *color);
}

void rlb_rectangle_outline(const Rectangle *rect, float thickness, const Color *color)
{
    DrawRectangleLinesEx(*rect, thickness, *color);
}

void rlb_triangle_f32(float ax, float ay, float bx, float by, float cx, float cy, const Color *color)
{
    DrawTriangle((Vector2){ ax, ay }, (Vector2){ bx, by }, (Vector2){ cx, cy }, *color);
}

void rlb_triangle_outline(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Color *color)
{
    DrawTriangleLines(*a, *b, *c, *color);
}

void rlb_triangle_fan(const Vector2 *points, int count, const Color *color)
{
    DrawTriangleFan(points, count, *color);
}

void rlb_triangle_strip(const Vector2 *points, int count, const Color *color)
{
    DrawTriangleStrip(points, count, *color);
}

void rlb_pixel_at(int x, int y, const Color *color)
{
    DrawPixel(x, y, *color);
}

void rlb_line_at(int x1, int y1, int x2, int y2, const Color *color)
{
    DrawLine(x1, y1, x2, y2, *color);
}

void rlb_bezier_line(const Vector2 *start, const Vector2 *end, float thickness, const Color *color)
{
    DrawLineBezier(*start, *end, thickness, *color);
}

void rlb_dashed_line(const Vector2 *start, const Vector2 *end, int dash, int gap, const Color *color)
{
    DrawLineDashed(*start, *end, dash, gap, *color);
}

void rlb_triangle_gradient(const Vector2 *a, const Vector2 *b, const Vector2 *c,
                           const Color *ca, const Color *cb, const Color *cc)
{
    DrawTriangleGradient(*a, *b, *c, *ca, *cb, *cc);
}

void rlb_thick_triangle_outline(const Vector2 *a, const Vector2 *b, const Vector2 *c,
                                float thickness, const Color *color)
{
    DrawTriangleLinesEx(*a, *b, *c, thickness, *color);
}

void rlb_rectangle_at(int x, int y, int width, int height, const Color *color)
{
    DrawRectangle(x, y, width, height, *color);
}

void rlb_sized_rectangle(const Vector2 *position, const Vector2 *size, const Color *color)
{
    DrawRectangleV(*position, *size, *color);
}

void rlb_rotated_rectangle(const Rectangle *rect, const Vector2 *origin, float rotation, const Color *color)
{
    DrawRectanglePro(*rect, *origin, rotation, *color);
}

void rlb_vertical_gradient(int x, int y, int width, int height, const Color *top, const Color *bottom)
{
    DrawRectangleGradientV(x, y, width, height, *top, *bottom);
}

void rlb_horizontal_gradient(int x, int y, int width, int height, const Color *left, const Color *right)
{
    DrawRectangleGradientH(x, y, width, height, *left, *right);
}

void rlb_rectangle_gradient(const Rectangle *rect, const Color *tl, const Color *bl, const Color *br, const Color *tr)
{
    DrawRectangleGradientEx(*rect, *tl, *bl, *br, *tr);
}

void rlb_rectangle_outline_at(int x, int y, int width, int height, const Color *color)
{
    DrawRectangleLines(x, y, width, height, *color);
}

void rlb_rounded_rectangle(const Rectangle *rect, float roundness, int segments, const Color *color)
{
    DrawRectangleRounded(*rect, roundness, segments, *color);
}

void rlb_rounded_rectangle_outline(const Rectangle *rect, float roundness, int segments, const Color *color)
{
    DrawRectangleRoundedLines(*rect, roundness, segments, *color);
}

void rlb_thick_rounded_rectangle_outline(const Rectangle *rect, float roundness, int segments,
                                         float thickness, const Color *color)
{
    DrawRectangleRoundedLinesEx(*rect, roundness, segments, thickness, *color);
}

void rlb_polygon(const Vector2 *center, int sides, float radius, float rotation, const Color *color)
{
    DrawPoly(*center, sides, radius, rotation, *color);
}

void rlb_polygon_outline(const Vector2 *center, int sides, float radius, float rotation, const Color *color)
{
    DrawPolyLines(*center, sides, radius, rotation, *color);
}

void rlb_thick_polygon_outline(const Vector2 *center, int sides, float radius, float rotation,
                               float thickness, const Color *color)
{
    DrawPolyLinesEx(*center, sides, radius, rotation, thickness, *color);
}

void rlb_circle_at(int x, int y, float radius, const Color *color)
{
    DrawCircle(x, y, radius, *color);
}

void rlb_circle_outline_at(int x, int y, float radius, const Color *color)
{
    DrawCircleLines(x, y, radius, *color);
}

void rlb_thick_circle_outline(const Vector2 *center, float radius, float thickness, const Color *color)
{
    DrawCircleLinesEx(*center, radius, thickness, *color);
}

void rlb_circle_gradient(const Vector2 *center, float radius, const Color *inner, const Color *outer)
{
    DrawCircleGradient(*center, radius, *inner, *outer);
}

void rlb_ellipse_at(int x, int y, float rx, float ry, const Color *color)
{
    DrawEllipse(x, y, rx, ry, *color);
}

void rlb_ellipse_outline_at(int x, int y, float rx, float ry, const Color *color)
{
    DrawEllipseLines(x, y, rx, ry, *color);
}

void rlb_thick_ellipse_outline(const Vector2 *center, float rx, float ry, float thickness, const Color *color)
{
    DrawEllipseLinesEx(*center, rx, ry, thickness, *color);
}

void rlb_sector(const Vector2 *center, float radius, float start, float end, int segments, const Color *color)
{
    DrawCircleSector(*center, radius, start, end, segments, *color);
}

void rlb_sector_outline(const Vector2 *center, float radius, float start, float end, int segments, const Color *color)
{
    DrawCircleSectorLines(*center, radius, start, end, segments, *color);
}

void rlb_thick_sector_outline(const Vector2 *center, float radius, float start, float end, int segments,
                              float thickness, const Color *color)
{
    DrawCircleSectorLinesEx(*center, radius, start, end, segments, thickness, *color);
}

void rlb_ring(const Vector2 *center, float inner, float outer, float start, float end, int segments, const Color *color)
{
    DrawRing(*center, inner, outer, start, end, segments, *color);
}

void rlb_ring_outline(const Vector2 *center, float inner, float outer, float start, float end,
                      int segments, const Color *color)
{
    DrawRingLines(*center, inner, outer, start, end, segments, *color);
}

void rlb_thick_ring_outline(const Vector2 *center, float inner, float outer, float start, float end,
                            int segments, float thickness, const Color *color)
{
    DrawRingLinesEx(*center, inner, outer, start, end, segments, thickness, *color);
}

void rlb_spline_linear(const Vector2 *points, int count, float thickness, const Color *color)
{
    DrawSplineLinear(points, count, thickness, *color);
}

void rlb_spline_basis(const Vector2 *points, int count, float thickness, const Color *color)
{
    DrawSplineBasis(points, count, thickness, *color);
}

void rlb_spline_catmull_rom(const Vector2 *points, int count, float thickness, const Color *color)
{
    DrawSplineCatmullRom(points, count, thickness, *color);
}

void rlb_spline_quadratic(const Vector2 *points, int count, float thickness, const Color *color)
{
    DrawSplineBezierQuadratic(points, count, thickness, *color);
}

void rlb_spline_cubic(const Vector2 *points, int count, float thickness, const Color *color)
{
    DrawSplineBezierCubic(points, count, thickness, *color);
}

void rlb_segment_linear(const Vector2 *a, const Vector2 *b, float thickness, const Color *color)
{
    DrawSplineSegmentLinear(*a, *b, thickness, *color);
}

void rlb_segment_basis(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d,
                       float thickness, const Color *color)
{
    DrawSplineSegmentBasis(*a, *b, *c, *d, thickness, *color);
}

void rlb_segment_catmull_rom(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d,
                             float thickness, const Color *color)
{
    DrawSplineSegmentCatmullRom(*a, *b, *c, *d, thickness, *color);
}

void rlb_segment_quadratic(const Vector2 *a, const Vector2 *b, const Vector2 *c, float thickness, const Color *color)
{
    DrawSplineSegmentBezierQuadratic(*a, *b, *c, thickness, *color);
}

void rlb_segment_cubic(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d,
                       float thickness, const Color *color)
{
    DrawSplineSegmentBezierCubic(*a, *b, *c, *d, thickness, *color);
}

Vector2 rlb_sample_linear_v2(const Vector2 *a, const Vector2 *b, float t)
{
    return GetSplinePointLinear(*a, *b, t);
}

Vector2 rlb_sample_basis_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d, float t)
{
    return GetSplinePointBasis(*a, *b, *c, *d, t);
}

Vector2 rlb_sample_catmull_rom_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d, float t)
{
    return GetSplinePointCatmullRom(*a, *b, *c, *d, t);
}

Vector2 rlb_sample_quadratic_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, float t)
{
    return GetSplinePointBezierQuadratic(*a, *b, *c, t);
}

Vector2 rlb_sample_cubic_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d, float t)
{
    return GetSplinePointBezierCubic(*a, *b, *c, *d, t);
}

bool rlb_point_rect_f32(float px, float py, float x, float y, float width, float height)
{
    return CheckCollisionPointRec((Vector2){ px, py }, (Rectangle){ x, y, width, height });
}

bool rlb_point_circle_f32(float px, float py, float cx, float cy, float radius)
{
    return CheckCollisionPointCircle((Vector2){ px, py }, (Vector2){ cx, cy }, radius);
}

bool rlb_point_triangle_f32(float px, float py, float ax, float ay, float bx, float by, float cx, float cy)
{
    return CheckCollisionPointTriangle((Vector2){ px, py }, (Vector2){ ax, ay },
                                       (Vector2){ bx, by }, (Vector2){ cx, cy });
}

bool rlb_point_polygon_f32(float x, float y, const Vector2 *points, int count)
{
    return CheckCollisionPointPoly((Vector2){ x, y }, points, count);
}

bool rlb_rects_f32(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
    return CheckCollisionRecs((Rectangle){ ax, ay, aw, ah }, (Rectangle){ bx, by, bw, bh });
}

void rlb_rect_intersection_f32(float ax, float ay, float aw, float ah,
                               float bx, float by, float bw, float bh, Rectangle *overlap)
{
    *overlap = GetCollisionRec((Rectangle){ ax, ay, aw, ah }, (Rectangle){ bx, by, bw, bh });
}

bool rlb_circles_f32(float ax, float ay, float ar, float bx, float by, float br)
{
    return CheckCollisionCircles((Vector2){ ax, ay }, ar, (Vector2){ bx, by }, br);
}

bool rlb_circle_rect_f32(float cx, float cy, float radius,
                         float x, float y, float width, float height)
{
    return CheckCollisionCircleRec((Vector2){ cx, cy }, radius, (Rectangle){ x, y, width, height });
}

bool rlb_segments_f32(float ax, float ay, float bx, float by,
                      float cx, float cy, float dx, float dy, Vector2 *point)
{
    return CheckCollisionLines((Vector2){ ax, ay }, (Vector2){ bx, by },
                               (Vector2){ cx, cy }, (Vector2){ dx, dy }, point);
}

bool rlb_point_segment_f32(float px, float py, float ax, float ay, float bx, float by, int threshold)
{
    return CheckCollisionPointLine((Vector2){ px, py }, (Vector2){ ax, ay }, (Vector2){ bx, by }, threshold);
}

bool rlb_circle_segment_f32(float cx, float cy, float radius, float ax, float ay, float bx, float by)
{
    return CheckCollisionCircleLine((Vector2){ cx, cy }, radius, (Vector2){ ax, ay }, (Vector2){ bx, by });
}
