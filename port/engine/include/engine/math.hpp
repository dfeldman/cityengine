#pragma once
// engine/math.hpp — the value types the glue uses, float precision, Godot's conventions (Basis stored by rows, column vectors, -Z forward).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace godot {
typedef float real_t;
constexpr float CMP_EPSILON = 0.00001f;
namespace Math {
inline float deg_to_rad(float d) { return d * 0.017453292519943295f; }
inline double deg_to_rad(double d) { return d * 0.017453292519943295; }
inline float rad_to_deg(float r) { return r * 57.29577951308232f; }
}  // namespace Math

enum Axis_ { AXIS_X_, AXIS_Y_, AXIS_Z_ };

struct Vector2i { int32_t x = 0, y = 0; Vector2i() {} Vector2i(int32_t a, int32_t b) : x(a), y(b) {} bool operator==(const Vector2i& o) const { return x == o.x && y == o.y; } };
struct Vector2 {
  union { struct { float x, y; }; struct { float width, height; }; float coord[2]; };
  Vector2() : x(0), y(0) {}
  Vector2(float a, float b) : x(a), y(b) {}
  Vector2(const Vector2i& v) : x((float)v.x), y((float)v.y) {}
  float& operator[](int i) { return coord[i]; }
  float operator[](int i) const { return coord[i]; }
  Vector2 operator+(const Vector2& o) const { return {x + o.x, y + o.y}; }
  Vector2 operator-(const Vector2& o) const { return {x - o.x, y - o.y}; }
  Vector2 operator*(float s) const { return {x * s, y * s}; }
  bool operator==(const Vector2& o) const { return x == o.x && y == o.y; }
  float length() const { return std::sqrt(x * x + y * y); }
};
struct Vector3 {
  union { struct { float x, y, z; }; float coord[3]; };
  Vector3() : x(0), y(0), z(0) {}
  Vector3(float a, float b, float c) : x(a), y(b), z(c) {}
  float& operator[](int i) { return coord[i]; }
  float operator[](int i) const { return coord[i]; }
  Vector3 operator+(const Vector3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vector3 operator-(const Vector3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vector3 operator*(const Vector3& o) const { return {x * o.x, y * o.y, z * o.z}; }
  Vector3 operator/(const Vector3& o) const { return {x / o.x, y / o.y, z / o.z}; }
  Vector3 operator*(float s) const { return {x * s, y * s, z * s}; }
  Vector3 operator/(float s) const { return {x / s, y / s, z / s}; }
  Vector3 operator-() const { return {-x, -y, -z}; }
  Vector3& operator+=(const Vector3& o) { x += o.x; y += o.y; z += o.z; return *this; }
  Vector3& operator-=(const Vector3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
  Vector3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
  bool operator==(const Vector3& o) const { return x == o.x && y == o.y && z == o.z; }
  bool operator!=(const Vector3& o) const { return !(*this == o); }
  float dot(const Vector3& o) const { return x * o.x + y * o.y + z * o.z; }
  Vector3 cross(const Vector3& o) const { return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x}; }
  float length_squared() const { return dot(*this); }
  float length() const { return std::sqrt(length_squared()); }
  Vector3 normalized() const { const float l = length_squared(); if (l == 0) return {}; const float s = std::sqrt(l); return {x / s, y / s, z / s}; }
  void normalize() { *this = normalized(); }
  float distance_to(const Vector3& o) const { return (o - *this).length(); }
  float distance_squared_to(const Vector3& o) const { return (o - *this).length_squared(); }
  Vector3 min(const Vector3& o) const { return {std::min(x, o.x), std::min(y, o.y), std::min(z, o.z)}; }
  Vector3 max(const Vector3& o) const { return {std::max(x, o.x), std::max(y, o.y), std::max(z, o.z)}; }
  Vector3 lerp(const Vector3& o, float t) const { return *this + (o - *this) * t; }
  Vector3 abs() const { return {std::fabs(x), std::fabs(y), std::fabs(z)}; }
};
inline Vector3 operator*(float s, const Vector3& v) { return v * s; }
struct Vector4 {
  union { struct { float x, y, z, w; }; float components[4]; };
  Vector4() : x(0), y(0), z(0), w(0) {}
  Vector4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
  float& operator[](int i) { return components[i]; }
  float operator[](int i) const { return components[i]; }
};

struct Color {
  union { struct { float r, g, b, a; }; float components[4]; };
  Color() : r(0), g(0), b(0), a(1) {}
  Color(float r_, float g_, float b_, float a_ = 1) : r(r_), g(g_), b(b_), a(a_) {}
  float& operator[](int i) { return components[i]; }
  float operator[](int i) const { return components[i]; }
  bool operator==(const Color& o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
  static float toLin(float c) { return c < 0.04045f ? c * (1.0f / 12.92f) : std::pow((c + 0.055f) * (1.0f / 1.055f), 2.4f); }
  static float toSrgb(float c) { return c < 0.0031308f ? 12.92f * c : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f; }
  static Color html(const std::string& h0) { const std::string h = !h0.empty() && h0[0] == '#' ? h0.substr(1) : h0; auto c = [&](size_t i) { return (float)std::strtol(h.substr(i * 2, 2).c_str(), nullptr, 16) / 255.0f; }; return {c(0), c(1), c(2), h.size() >= 8 ? c(3) : 1.0f}; }
  Color srgb_to_linear() const { return {toLin(r), toLin(g), toLin(b), a}; }
  Color linear_to_srgb() const { return {toSrgb(r), toSrgb(g), toSrgb(b), a}; }
  Color lerp(const Color& o, float t) const { return {r + (o.r - r) * t, g + (o.g - g) * t, b + (o.b - b) * t, a + (o.a - a) * t}; }
};

struct Quaternion {
  float x = 0, y = 0, z = 0, w = 1;
  Quaternion() {}
  Quaternion(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
  Quaternion normalized() const { const float l = std::sqrt(x * x + y * y + z * z + w * w); return l > 0 ? Quaternion(x / l, y / l, z / l, w / l) : Quaternion(); }
};

struct Basis {
  Vector3 rows[3] = {Vector3(1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, 1)};
  Basis() {}
  Basis(float xx, float xy, float xz, float yx, float yy, float yz, float zx, float zy, float zz) { rows[0] = {xx, xy, xz}; rows[1] = {yx, yy, yz}; rows[2] = {zx, zy, zz}; }
  Basis(const Vector3& cx, const Vector3& cy, const Vector3& cz) { set_column(0, cx); set_column(1, cy); set_column(2, cz); }
  Basis(const Vector3& axis, float angle) {
    const float c = std::cos(angle), s = std::sin(angle), t = 1 - c; const Vector3 a = axis;
    rows[0] = {a.x * a.x + c * (1 - a.x * a.x), a.x * a.y * t - a.z * s, a.z * a.x * t + a.y * s};
    rows[1] = {a.x * a.y * t + a.z * s, a.y * a.y + c * (1 - a.y * a.y), a.y * a.z * t - a.x * s};
    rows[2] = {a.z * a.x * t - a.y * s, a.y * a.z * t + a.x * s, a.z * a.z + c * (1 - a.z * a.z)};
  }
  Basis(const Quaternion& q) {
    const float d = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w, s = 2.0f / d;
    const float xs = q.x * s, ys = q.y * s, zs = q.z * s, wx = q.w * xs, wy = q.w * ys, wz = q.w * zs, xx = q.x * xs, xy = q.x * ys, xz = q.x * zs, yy = q.y * ys, yz = q.y * zs, zz = q.z * zs;
    rows[0] = {1 - (yy + zz), xy - wz, xz + wy}; rows[1] = {xy + wz, 1 - (xx + zz), yz - wx}; rows[2] = {xz - wy, yz + wx, 1 - (xx + yy)};
  }
  Vector3& operator[](int i) { return rows[i]; }
  const Vector3& operator[](int i) const { return rows[i]; }
  Vector3 get_column(int i) const { return {rows[0][i], rows[1][i], rows[2][i]}; }
  void set_column(int i, const Vector3& v) { rows[0][i] = v.x; rows[1][i] = v.y; rows[2][i] = v.z; }
  Vector3 xform(const Vector3& v) const { return {rows[0].dot(v), rows[1].dot(v), rows[2].dot(v)}; }
  Basis transposed() const { return {rows[0].x, rows[1].x, rows[2].x, rows[0].y, rows[1].y, rows[2].y, rows[0].z, rows[1].z, rows[2].z}; }
  Basis operator*(const Basis& m) const { Basis r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.rows[i][j] = rows[i][0] * m.rows[0][j] + rows[i][1] * m.rows[1][j] + rows[i][2] * m.rows[2][j]; return r; }
  Basis operator*(float s) const { Basis r = *this; for (auto& v : r.rows) v *= s; return r; }
  float determinant() const { return rows[0].dot(rows[1].cross(rows[2])); }
  Basis inverse() const {
    const Vector3 a = rows[0], b = rows[1], c = rows[2]; const Vector3 bc = b.cross(c), ca = c.cross(a), ab = a.cross(b); const float d = a.dot(bc);
    if (d == 0) return Basis(0, 0, 0, 0, 0, 0, 0, 0, 0);
    const float s = 1 / d; return {bc.x * s, ca.x * s, ab.x * s, bc.y * s, ca.y * s, ab.y * s, bc.z * s, ca.z * s, ab.z * s};
  }
  Basis scaled(const Vector3& s) const { Basis r = *this; r.rows[0] *= s.x; r.rows[1] *= s.y; r.rows[2] *= s.z; return r; }
  Basis scaled_local(const Vector3& s) const { Basis r = *this; for (int i = 0; i < 3; i++) r.rows[i] = r.rows[i] * s; return r; }
  static Basis from_scale(const Vector3& s) { return {s.x, 0, 0, 0, s.y, 0, 0, 0, s.z}; }
  Vector3 get_scale_abs() const { return {get_column(0).length(), get_column(1).length(), get_column(2).length()}; }
  Vector3 get_scale() const { const float s = determinant() < 0 ? -1.0f : 1.0f; return get_scale_abs() * s; }
  Basis orthonormalized() const { Vector3 x = get_column(0).normalized(), y = get_column(1), z = get_column(2); y = (y - x * x.dot(y)).normalized(); z = (z - x * x.dot(z) - y * y.dot(z)).normalized(); return {x, y, z}; }
  Basis rotated(const Vector3& axis, float angle) const { return Basis(axis, angle) * *this; }
  static Basis looking_at(const Vector3& target, const Vector3& up = Vector3(0, 1, 0)) { const Vector3 z = (-target).normalized(); const Vector3 x = up.cross(z).normalized(); return {x, z.cross(x), z}; }
  /** YXZ order, as Node3D.rotation */
  static Basis from_euler(const Vector3& e) { return Basis(Vector3(0, 1, 0), e.y) * Basis(Vector3(1, 0, 0), e.x) * Basis(Vector3(0, 0, 1), e.z); }
  Vector3 get_euler() const { const float m12 = rows[1][2]; if (m12 > 0.999999f) return {-1.5707963f, std::atan2(rows[0][1], rows[0][0]), 0}; if (m12 < -0.999999f) return {1.5707963f, std::atan2(-rows[0][1], rows[0][0]), 0}; return {std::asin(-m12), std::atan2(rows[0][2], rows[2][2]), std::atan2(rows[1][0], rows[1][1])}; }
};

struct AABB {
  Vector3 position, size;
  AABB() {}
  AABB(const Vector3& p, const Vector3& s) : position(p), size(s) {}
  Vector3 get_center() const { return position + size * 0.5f; }
  Vector3 get_end() const { return position + size; }
  Vector3 get_size() const { return size; }
  Vector3 get_position() const { return position; }
  bool has_surface() const { return size.x > 0 || size.y > 0 || size.z > 0; }
  AABB merge(const AABB& o) const { const Vector3 lo = position.min(o.position), hi = get_end().max(o.get_end()); return {lo, hi - lo}; }
  void expand_to(const Vector3& p) { const Vector3 lo = position.min(p), hi = get_end().max(p); position = lo; size = hi - lo; }
  AABB grow(float g) const { return {position - Vector3(g, g, g), size + Vector3(g, g, g) * 2}; }
};

struct Transform3D {
  Basis basis; Vector3 origin;
  Transform3D() {}
  Transform3D(const Basis& b, const Vector3& o = Vector3()) : basis(b), origin(o) {}
  Transform3D(const Vector3& x, const Vector3& y, const Vector3& z, const Vector3& o) : basis(x, y, z), origin(o) {}
  Vector3 xform(const Vector3& v) const { return basis.xform(v) + origin; }
  Transform3D operator*(const Transform3D& t) const { return {basis * t.basis, xform(t.origin)}; }
  Vector3 operator*(const Vector3& v) const { return xform(v); }
  Transform3D affine_inverse() const { const Basis i = basis.inverse(); return {i, i.xform(-origin)}; }
  Transform3D inverse() const { const Basis i = basis.transposed(); return {i, i.xform(-origin)}; }
  Transform3D translated(const Vector3& v) const { return {basis, origin + v}; }
  Transform3D translated_local(const Vector3& v) const { return {basis, origin + basis.xform(v)}; }
  Transform3D scaled(const Vector3& s) const { return {basis.scaled(s), origin * s}; }
  Transform3D scaled_local(const Vector3& s) const { return {basis.scaled_local(s), origin}; }
  Transform3D rotated(const Vector3& a, float r) const { return Transform3D(Basis(a, r)) * *this; }
  Transform3D rotated_local(const Vector3& a, float r) const { return *this * Transform3D(Basis(a, r)); }
  Transform3D looking_at(const Vector3& target, const Vector3& up = Vector3(0, 1, 0)) const { return {Basis::looking_at(target - origin, up), origin}; }
  /** the box round the transformed box */
  AABB xform(const AABB& b) const {
    Vector3 lo = origin, hi = origin; const Vector3 e = b.get_end();
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { const float p = basis.rows[i][j] * b.position[j], q = basis.rows[i][j] * e[j]; lo[i] += std::min(p, q); hi[i] += std::max(p, q); }
    return {lo, hi - lo};
  }
};
struct Rect2 { Vector2 position, size; Rect2() {} Rect2(const Vector2& p, const Vector2& s) : position(p), size(s) {} Rect2(float x, float y, float w, float h) : position(x, y), size(w, h) {} };
}  // namespace godot
