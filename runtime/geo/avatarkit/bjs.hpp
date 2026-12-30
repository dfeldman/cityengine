// avatarkit/bjs.hpp — the Babylon.js 9.26 maths avatarkit's animation stands on (Vector3, Quaternion, Matrix), operation for operation so the
// doubles and the float32 matrix roundings match. Vector3/Quaternion hold doubles; Matrix holds float[16] (Babylon's default MatrixCurrentType
// is Float32Array: every write rounds to float, every read promotes to double). Source: @babylonjs/core/Maths/math.vector.pure.js,
// ThinMaths/thinMath.matrix.functions.js. Compile with -ffp-contract=off. Only the methods the kit calls are here.
#pragma once
#include <cmath>
#include <cstdint>

#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace avatarkit {
namespace bjs {

struct Vector3 {  // math.vector.pure.js:1000 Vector3
  double x = 0, y = 0, z = 0;
  Vector3() = default;
  Vector3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}
  static Vector3 Zero() { return Vector3(0, 0, 0); }
  Vector3 clone() const { return *this; }
  Vector3& set(double a, double b, double c) { x = a; y = b; z = c; return *this; }
  Vector3& setAll(double v) { x = y = z = v; return *this; }
  Vector3& copyFrom(const Vector3& o) { x = o.x; y = o.y; z = o.z; return *this; }
  Vector3 add(const Vector3& o) const { return Vector3(x + o.x, y + o.y, z + o.z); }  // :1103
  Vector3& addInPlace(const Vector3& o) { x += o.x; y += o.y; z += o.z; return *this; }
  Vector3 subtract(const Vector3& o) const { return Vector3(x - o.x, y - o.y, z - o.z); }  // :1139
  const Vector3& subtractToRef(const Vector3& o, Vector3& r) const { r.x = x - o.x; r.y = y - o.y; r.z = z - o.z; return r; }
  const Vector3& addToRef(const Vector3& o, Vector3& r) const { r.x = x + o.x; r.y = y + o.y; r.z = z + o.z; return r; }
  Vector3 scale(double s) const { return Vector3(x * s, y * s, z * s); }  // :1231
  Vector3& scaleInPlace(double s) { x *= s; y *= s; z *= s; return *this; }
  double lengthSquared() const { return x * x + y * y + z * z; }  // :1635
  double length() const { return std::sqrt(lengthSquared()); }  // :1626
  Vector3& normalize() {  // :1650 normalizeFromLength(length())
    double len = length();
    if (len == 0 || len == 1.0) return *this;
    return scaleInPlace(1.0 / len);
  }
  Vector3 normalizeToNew() const {  // :1724 normalizeToRef
    double len = length();
    if (len == 0 || len == 1.0) return *this;
    return scale(1.0 / len);
  }
  static double Dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }  // :2413
  static Vector3 Cross(const Vector3& l, const Vector3& r) {  // :2446 CrossToRef
    double x = l.y * r.z - l.z * r.y;
    double y = l.z * r.x - l.x * r.z;
    double z = l.x * r.y - l.y * r.x;
    return Vector3(x, y, z);
  }
  static double DistanceSquared(const Vector3& a, const Vector3& b) { double x = a.x - b.x, y = a.y - b.y, z = a.z - b.z; return x * x + y * y + z * z; }  // :2655
  static double Distance(const Vector3& a, const Vector3& b) { return std::sqrt(DistanceSquared(a, b)); }  // :2645
  static void LerpToRef(const Vector3& s, const Vector3& e, double amount, Vector3& r) {  // :2399
    r.x = s.x + (e.x - s.x) * amount;
    r.y = s.y + (e.y - s.y) * amount;
    r.z = s.z + (e.z - s.z) * amount;
  }
};

struct Matrix {  // math.vector.pure.js:5330 Matrix, Float32Array storage
  float m[16];
  Matrix() { for (auto& v : m) v = 0; }
  static Matrix Identity() { Matrix r; r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1; return r; }
  static Matrix Translation(double x, double y, double z) {  // :6800
    Matrix r = Identity();
    r.m[12] = (float)x; r.m[13] = (float)y; r.m[14] = (float)z;
    return r;
  }
  // :6499 ComposeToRef(scale, rotation, translation)
  static void ComposeToRef(const Vector3& scale, double x, double y, double z, double w, const Vector3& t, Matrix& result) {
    float* m = result.m;
    double x2 = x + x, y2 = y + y, z2 = z + z;
    double xx = x * x2, xy = x * y2, xz = x * z2;
    double yy = y * y2, yz = y * z2, zz = z * z2;
    double wx = w * x2, wy = w * y2, wz = w * z2;
    double sx = scale.x, sy = scale.y, sz = scale.z;
    m[0] = (float)((1 - (yy + zz)) * sx);
    m[1] = (float)((xy + wz) * sx);
    m[2] = (float)((xz - wy) * sx);
    m[3] = 0;
    m[4] = (float)((xy - wz) * sy);
    m[5] = (float)((1 - (xx + zz)) * sy);
    m[6] = (float)((yz + wx) * sy);
    m[7] = 0;
    m[8] = (float)((xz + wy) * sz);
    m[9] = (float)((yz - wx) * sz);
    m[10] = (float)((1 - (xx + yy)) * sz);
    m[11] = 0;
    m[12] = (float)t.x;
    m[13] = (float)t.y;
    m[14] = (float)t.z;
    m[15] = 1;
  }
  // thinMath.matrix.functions.js MultiplyMatricesToArray(a, b, output, offset): this * other, computed in double, stored as float
  void multiplyToArray(const Matrix& other, float* out) const {
    double tm0 = m[0], tm1 = m[1], tm2 = m[2], tm3 = m[3], tm4 = m[4], tm5 = m[5], tm6 = m[6], tm7 = m[7];
    double tm8 = m[8], tm9 = m[9], tm10 = m[10], tm11 = m[11], tm12 = m[12], tm13 = m[13], tm14 = m[14], tm15 = m[15];
    const float* o = other.m;
    double om0 = o[0], om1 = o[1], om2 = o[2], om3 = o[3], om4 = o[4], om5 = o[5], om6 = o[6], om7 = o[7];
    double om8 = o[8], om9 = o[9], om10 = o[10], om11 = o[11], om12 = o[12], om13 = o[13], om14 = o[14], om15 = o[15];
    out[0] = (float)(tm0 * om0 + tm1 * om4 + tm2 * om8 + tm3 * om12);
    out[1] = (float)(tm0 * om1 + tm1 * om5 + tm2 * om9 + tm3 * om13);
    out[2] = (float)(tm0 * om2 + tm1 * om6 + tm2 * om10 + tm3 * om14);
    out[3] = (float)(tm0 * om3 + tm1 * om7 + tm2 * om11 + tm3 * om15);
    out[4] = (float)(tm4 * om0 + tm5 * om4 + tm6 * om8 + tm7 * om12);
    out[5] = (float)(tm4 * om1 + tm5 * om5 + tm6 * om9 + tm7 * om13);
    out[6] = (float)(tm4 * om2 + tm5 * om6 + tm6 * om10 + tm7 * om14);
    out[7] = (float)(tm4 * om3 + tm5 * om7 + tm6 * om11 + tm7 * om15);
    out[8] = (float)(tm8 * om0 + tm9 * om4 + tm10 * om8 + tm11 * om12);
    out[9] = (float)(tm8 * om1 + tm9 * om5 + tm10 * om9 + tm11 * om13);
    out[10] = (float)(tm8 * om2 + tm9 * om6 + tm10 * om10 + tm11 * om14);
    out[11] = (float)(tm8 * om3 + tm9 * om7 + tm10 * om11 + tm11 * om15);
    out[12] = (float)(tm12 * om0 + tm13 * om4 + tm14 * om8 + tm15 * om12);
    out[13] = (float)(tm12 * om1 + tm13 * om5 + tm14 * om9 + tm15 * om13);
    out[14] = (float)(tm12 * om2 + tm13 * om6 + tm14 * om10 + tm15 * om14);
    out[15] = (float)(tm12 * om3 + tm13 * om7 + tm14 * om11 + tm15 * om15);
  }
  void multiplyToRef(const Matrix& other, Matrix& result) const {  // :5864 (read everything, then write: safe in place)
    float tmp[16];
    multiplyToArray(other, tmp);
    for (int i = 0; i < 16; i++) result.m[i] = tmp[i];
  }
  // :5674 invertToRef via InvertMatrixToArray (isIdentity short-cut: the identity inverts to itself, which the cofactor path also gives)
  bool invertToRef(Matrix& target) const {
    double m00 = m[0], m01 = m[1], m02 = m[2], m03 = m[3];
    double m10 = m[4], m11 = m[5], m12 = m[6], m13 = m[7];
    double m20 = m[8], m21 = m[9], m22 = m[10], m23 = m[11];
    double m30 = m[12], m31 = m[13], m32 = m[14], m33 = m[15];
    double det_22_33 = m22 * m33 - m32 * m23, det_21_33 = m21 * m33 - m31 * m23, det_21_32 = m21 * m32 - m31 * m22;
    double det_20_33 = m20 * m33 - m30 * m23, det_20_32 = m20 * m32 - m22 * m30, det_20_31 = m20 * m31 - m30 * m21;
    double cofact_00 = +(m11 * det_22_33 - m12 * det_21_33 + m13 * det_21_32);
    double cofact_01 = -(m10 * det_22_33 - m12 * det_20_33 + m13 * det_20_32);
    double cofact_02 = +(m10 * det_21_33 - m11 * det_20_33 + m13 * det_20_31);
    double cofact_03 = -(m10 * det_21_32 - m11 * det_20_32 + m12 * det_20_31);
    double det = m00 * cofact_00 + m01 * cofact_01 + m02 * cofact_02 + m03 * cofact_03;
    if (det == 0) return false;
    double detInv = 1 / det;
    double det_12_33 = m12 * m33 - m32 * m13, det_11_33 = m11 * m33 - m31 * m13, det_11_32 = m11 * m32 - m31 * m12;
    double det_10_33 = m10 * m33 - m30 * m13, det_10_32 = m10 * m32 - m30 * m12, det_10_31 = m10 * m31 - m30 * m11;
    double det_12_23 = m12 * m23 - m22 * m13, det_11_23 = m11 * m23 - m21 * m13, det_11_22 = m11 * m22 - m21 * m12;
    double det_10_23 = m10 * m23 - m20 * m13, det_10_22 = m10 * m22 - m20 * m12, det_10_21 = m10 * m21 - m20 * m11;
    double cofact_10 = -(m01 * det_22_33 - m02 * det_21_33 + m03 * det_21_32);
    double cofact_11 = +(m00 * det_22_33 - m02 * det_20_33 + m03 * det_20_32);
    double cofact_12 = -(m00 * det_21_33 - m01 * det_20_33 + m03 * det_20_31);
    double cofact_13 = +(m00 * det_21_32 - m01 * det_20_32 + m02 * det_20_31);
    double cofact_20 = +(m01 * det_12_33 - m02 * det_11_33 + m03 * det_11_32);
    double cofact_21 = -(m00 * det_12_33 - m02 * det_10_33 + m03 * det_10_32);
    double cofact_22 = +(m00 * det_11_33 - m01 * det_10_33 + m03 * det_10_31);
    double cofact_23 = -(m00 * det_11_32 - m01 * det_10_32 + m02 * det_10_31);
    double cofact_30 = -(m01 * det_12_23 - m02 * det_11_23 + m03 * det_11_22);
    double cofact_31 = +(m00 * det_12_23 - m02 * det_10_23 + m03 * det_10_22);
    double cofact_32 = -(m00 * det_11_23 - m01 * det_10_23 + m03 * det_10_21);
    double cofact_33 = +(m00 * det_11_22 - m01 * det_10_22 + m02 * det_10_21);
    float* t = target.m;
    t[0] = (float)(cofact_00 * detInv); t[1] = (float)(cofact_10 * detInv); t[2] = (float)(cofact_20 * detInv); t[3] = (float)(cofact_30 * detInv);
    t[4] = (float)(cofact_01 * detInv); t[5] = (float)(cofact_11 * detInv); t[6] = (float)(cofact_21 * detInv); t[7] = (float)(cofact_31 * detInv);
    t[8] = (float)(cofact_02 * detInv); t[9] = (float)(cofact_12 * detInv); t[10] = (float)(cofact_22 * detInv); t[11] = (float)(cofact_32 * detInv);
    t[12] = (float)(cofact_03 * detInv); t[13] = (float)(cofact_13 * detInv); t[14] = (float)(cofact_23 * detInv); t[15] = (float)(cofact_33 * detInv);
    return true;
  }
  // :7561 FromQuaternionToRef
  static void FromQuaternionToRef(double qx, double qy, double qz, double qw, Matrix& r) {
    double xx = qx * qx, yy = qy * qy, zz = qz * qz, xy = qx * qy, zw = qz * qw, zx = qz * qx, yw = qy * qw, yz = qy * qz, xw = qx * qw;
    float* m = r.m;
    m[0] = (float)(1.0 - 2.0 * (yy + zz));
    m[1] = (float)(2.0 * (xy + zw));
    m[2] = (float)(2.0 * (zx - yw));
    m[3] = 0;
    m[4] = (float)(2.0 * (xy - zw));
    m[5] = (float)(1.0 - 2.0 * (zz + xx));
    m[6] = (float)(2.0 * (yz + xw));
    m[7] = 0;
    m[8] = (float)(2.0 * (zx + yw));
    m[9] = (float)(2.0 * (yz - xw));
    m[10] = (float)(1.0 - 2.0 * (yy + xx));
    m[11] = 0;
    m[12] = 0; m[13] = 0; m[14] = 0; m[15] = 1;
  }
};

struct Quaternion {  // math.vector.pure.js:3990 Quaternion
  double x = 0, y = 0, z = 0, w = 1;
  Quaternion() = default;
  Quaternion(double x_, double y_, double z_, double w_) : x(x_), y(y_), z(z_), w(w_) {}
  static Quaternion Identity() { return Quaternion(0, 0, 0, 1); }
  Quaternion& set(double a, double b, double c, double d) { x = a; y = b; z = c; w = d; return *this; }
  Quaternion& copyFrom(const Quaternion& o) { x = o.x; y = o.y; z = o.z; w = o.w; return *this; }
  double lengthSquared() const { return x * x + y * y + z * z + w * w; }
  double length() const { return std::sqrt(lengthSquared()); }  // :4458
  Quaternion& scaleInPlace(double v) { x *= v; y *= v; z *= v; w *= v; return *this; }  // :4206
  Quaternion& normalize() {  // :4466 normalizeFromLength(length())
    double len = length();
    if (len == 0 || len == 1.0) return *this;
    return scaleInPlace(1.0 / len);
  }
  // :4247 multiplyToRef (reads this and q1 before writing: in place is safe)
  Quaternion& multiplyToRef(const Quaternion& q1, Quaternion& result) const {
    double nx = x * q1.w + y * q1.z - z * q1.y + w * q1.x;
    double ny = -x * q1.z + y * q1.w + z * q1.x + w * q1.y;
    double nz = x * q1.y - y * q1.x + z * q1.w + w * q1.z;
    double nw = -x * q1.x - y * q1.y - z * q1.z + w * q1.w;
    result.set(nx, ny, nz, nw);
    return result;
  }
  Quaternion multiply(const Quaternion& q1) const { Quaternion r(0, 0, 0, 1); multiplyToRef(q1, r); return r; }  // :4235
  static Quaternion Inverse(const Quaternion& q) { return Quaternion(-q.x, -q.y, -q.z, q.w); }  // :4755 InverseToRef
  static double Dot(const Quaternion& a, const Quaternion& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }  // :4701
  // :4792 RotationAxisToRef
  static Quaternion RotationAxis(const Vector3& axis, double angle) {
    Quaternion r;
    r.w = jsCos(angle / 2);
    double sinByLength = jsSin(angle / 2) / axis.length();
    r.x = axis.x * sinByLength;
    r.y = axis.y * sinByLength;
    r.z = axis.z * sinByLength;
    return r;
  }
  // :4900 FromUnitVectorsToRef (epsilon = Babylon Epsilon 0.001)
  static Quaternion FromUnitVectors(const Vector3& from, const Vector3& to, double epsilon = 0.001) {
    Quaternion result;
    double r = Vector3::Dot(from, to) + 1;
    if (r < epsilon) {
      if (std::fabs(from.x) > std::fabs(from.z)) result.set(-from.y, from.x, 0, 0);
      else result.set(0, -from.z, from.y, 0);
    } else {
      Vector3 c = Vector3::Cross(from, to);
      result.set(c.x, c.y, c.z, r);
    }
    return result.normalize();
  }
  // :5098 SlerpToRef
  static void SlerpToRef(const Quaternion& left, const Quaternion& right, double amount, Quaternion& result) {
    double num2, num3;
    double num4 = left.x * right.x + left.y * right.y + left.z * right.z + left.w * right.w;
    bool flag = false;
    if (num4 < 0) { flag = true; num4 = -num4; }
    if (num4 > 0.999999) {
      num3 = 1 - amount;
      num2 = flag ? -amount : amount;
    } else {
      double num5 = jsAcos(num4);
      double num6 = 1.0 / jsSin(num5);
      num3 = jsSin((1.0 - amount) * num5) * num6;
      num2 = flag ? -jsSin(amount * num5) * num6 : jsSin(amount * num5) * num6;
    }
    result.x = num3 * left.x + num2 * right.x;
    result.y = num3 * left.y + num2 * right.y;
    result.z = num3 * left.z + num2 * right.z;
    result.w = num3 * left.w + num2 * right.w;
  }
};

// Vector3.rotateByQuaternionToRef (:1677): the quaternion goes through a Float32 rotation matrix, then TransformCoordinatesToRef (:2184)
inline Vector3 rotateByQuaternion(const Vector3& v, const Quaternion& q) {
  Matrix M;
  Matrix::FromQuaternionToRef(q.x, q.y, q.z, q.w, M);
  const float* m = M.m;
  double rx = v.x * m[0] + v.y * m[4] + v.z * m[8] + m[12];
  double ry = v.x * m[1] + v.y * m[5] + v.z * m[9] + m[13];
  double rz = v.x * m[2] + v.y * m[6] + v.z * m[10] + m[14];
  double rw = 1 / (v.x * m[3] + v.y * m[7] + v.z * m[11] + m[15]);
  return Vector3(rx * rw, ry * rw, rz * rw);
}

}  // namespace bjs
}  // namespace avatarkit
}  // namespace geo
