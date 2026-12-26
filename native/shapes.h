#ifndef RLB_SHAPES_H
#define RLB_SHAPES_H

#include "raylib.h"

void rlb_pixel(const Vector2 *position, const Color *color);
void rlb_line(const Vector2 *start, const Vector2 *end, const Color *color);
void rlb_thick_line_f32(float sx, float sy, float ex, float ey, float thickness, const Color *color);
void rlb_line_strip(const Vector2 *points, int count, const Color *color);
void rlb_circle(const Vector2 *center, float radius, const Color *color);
void rlb_circle_outline(const Vector2 *center, float radius, const Color *color);
void rlb_ellipse(const Vector2 *center, float radius_x, float radius_y, const Color *color);
void rlb_ellipse_outline(const Vector2 *center, float radius_x, float radius_y, const Color *color);
void rlb_rectangle(const Rectangle *rect, const Color *color);
void rlb_rectangle_outline(const Rectangle *rect, float thickness, const Color *color);
void rlb_triangle_f32(float ax, float ay, float bx, float by, float cx, float cy, const Color *color);
void rlb_triangle_outline(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Color *color);
void rlb_triangle_fan(const Vector2 *points, int count, const Color *color);
void rlb_triangle_strip(const Vector2 *points, int count, const Color *color);

void rlb_pixel_at(int x, int y, const Color *color);
void rlb_line_at(int x1, int y1, int x2, int y2, const Color *color);
void rlb_bezier_line(const Vector2 *start, const Vector2 *end, float thickness, const Color *color);
void rlb_dashed_line(const Vector2 *start, const Vector2 *end, int dash, int gap, const Color *color);
void rlb_triangle_gradient(const Vector2 *a, const Vector2 *b, const Vector2 *c,
                           const Color *ca, const Color *cb, const Color *cc);
void rlb_thick_triangle_outline(const Vector2 *a, const Vector2 *b, const Vector2 *c,
                                float thickness, const Color *color);
void rlb_rectangle_at(int x, int y, int width, int height, const Color *color);
void rlb_sized_rectangle(const Vector2 *position, const Vector2 *size, const Color *color);
void rlb_rotated_rectangle(const Rectangle *rect, const Vector2 *origin, float rotation, const Color *color);
void rlb_vertical_gradient(int x, int y, int width, int height, const Color *top, const Color *bottom);
void rlb_horizontal_gradient(int x, int y, int width, int height, const Color *left, const Color *right);
void rlb_rectangle_gradient(const Rectangle *rect, const Color *tl, const Color *bl, const Color *br, const Color *tr);
void rlb_rectangle_outline_at(int x, int y, int width, int height, const Color *color);
void rlb_rounded_rectangle(const Rectangle *rect, float roundness, int segments, const Color *color);
void rlb_rounded_rectangle_outline(const Rectangle *rect, float roundness, int segments, const Color *color);
void rlb_thick_rounded_rectangle_outline(const Rectangle *rect, float roundness, int segments,
                                         float thickness, const Color *color);
void rlb_polygon(const Vector2 *center, int sides, float radius, float rotation, const Color *color);
void rlb_polygon_outline(const Vector2 *center, int sides, float radius, float rotation, const Color *color);
void rlb_thick_polygon_outline(const Vector2 *center, int sides, float radius, float rotation,
                               float thickness, const Color *color);
void rlb_circle_at(int x, int y, float radius, const Color *color);
void rlb_circle_outline_at(int x, int y, float radius, const Color *color);
void rlb_thick_circle_outline(const Vector2 *center, float radius, float thickness, const Color *color);
void rlb_circle_gradient(const Vector2 *center, float radius, const Color *inner, const Color *outer);
void rlb_ellipse_at(int x, int y, float rx, float ry, const Color *color);
void rlb_ellipse_outline_at(int x, int y, float rx, float ry, const Color *color);
void rlb_thick_ellipse_outline(const Vector2 *center, float rx, float ry, float thickness, const Color *color);
void rlb_sector(const Vector2 *center, float radius, float start, float end, int segments, const Color *color);
void rlb_sector_outline(const Vector2 *center, float radius, float start, float end, int segments, const Color *color);
void rlb_thick_sector_outline(const Vector2 *center, float radius, float start, float end, int segments,
                              float thickness, const Color *color);
void rlb_ring(const Vector2 *center, float inner, float outer, float start, float end, int segments, const Color *color);
void rlb_ring_outline(const Vector2 *center, float inner, float outer, float start, float end,
                      int segments, const Color *color);
void rlb_thick_ring_outline(const Vector2 *center, float inner, float outer, float start, float end,
                            int segments, float thickness, const Color *color);

void rlb_spline_linear(const Vector2 *points, int count, float thickness, const Color *color);
void rlb_spline_basis(const Vector2 *points, int count, float thickness, const Color *color);
void rlb_spline_catmull_rom(const Vector2 *points, int count, float thickness, const Color *color);
void rlb_spline_quadratic(const Vector2 *points, int count, float thickness, const Color *color);
void rlb_spline_cubic(const Vector2 *points, int count, float thickness, const Color *color);
void rlb_segment_linear(const Vector2 *a, const Vector2 *b, float thickness, const Color *color);
void rlb_segment_basis(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d,
                       float thickness, const Color *color);
void rlb_segment_catmull_rom(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d,
                             float thickness, const Color *color);
void rlb_segment_quadratic(const Vector2 *a, const Vector2 *b, const Vector2 *c, float thickness, const Color *color);
void rlb_segment_cubic(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d,
                       float thickness, const Color *color);
Vector2 rlb_sample_linear_v2(const Vector2 *a, const Vector2 *b, float t);
Vector2 rlb_sample_basis_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d, float t);
Vector2 rlb_sample_catmull_rom_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d, float t);
Vector2 rlb_sample_quadratic_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, float t);
Vector2 rlb_sample_cubic_v2(const Vector2 *a, const Vector2 *b, const Vector2 *c, const Vector2 *d, float t);

bool rlb_point_rect_f32(float px, float py, float x, float y, float width, float height);
bool rlb_point_circle_f32(float px, float py, float cx, float cy, float radius);
bool rlb_point_triangle_f32(float px, float py, float ax, float ay, float bx, float by, float cx, float cy);
bool rlb_point_polygon_f32(float x, float y, const Vector2 *points, int count);
bool rlb_rects_f32(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh);
void rlb_rect_intersection_f32(float ax, float ay, float aw, float ah,
                               float bx, float by, float bw, float bh, Rectangle *overlap);
bool rlb_circles_f32(float ax, float ay, float ar, float bx, float by, float br);
bool rlb_circle_rect_f32(float cx, float cy, float radius,
                         float x, float y, float width, float height);
bool rlb_segments_f32(float ax, float ay, float bx, float by,
                      float cx, float cy, float dx, float dy, Vector2 *point);
bool rlb_point_segment_f32(float px, float py, float ax, float ay, float bx, float by, int threshold);
bool rlb_circle_segment_f32(float cx, float cy, float radius, float ax, float ay, float bx, float by);

#endif
