// avatarkit/bike.hpp — the avatarkit bike (avatarkit src/render/bike.ts) and the crowd's props (cityengine render/skateboard.ts, wheelchair.ts), with the slice of Babylon 9.26 they
// stand on: MeshBuilder.CreateTube (Path3D + CreateRibbon + VertexData.ComputeNormals), CreateTorus, CreateCylinder, CreateSphere, CreateBox, TransformNode world matrices
// (Euler -> quaternion -> ComposeToRef, the pivot branch, float32 matrices), Mesh.MergeMeshes and bakeTransformIntoVertices, and the two consumers' reads of the result:
// crowd-baked.ts variant() (every bike mesh into mergedVariant as a rigid prop) and rider.ts mergeBike() (one mesh per moving part). UVs are not built: nothing reads them.
// Source: @babylonjs/core Meshes/Builders/{tube,ribbon,torus,cylinder,sphere,box}Builder.pure.js, mesh.vertexData.js, Maths/math.path.js, Meshes/transformNode.pure.js. Compile with -ffp-contract=off.
//
// Array types matter for the bits: tube/ribbon data is a Float32Array (every store rounds to float); torus, cylinder, sphere and box data are plain JS arrays of doubles and stay
// doubles through a merge unless the first mesh merged is a Float32Array (then the later meshes are rounded on the copy and transformed in float). `Buf::f32` carries that.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "crowd_baked.hpp"

namespace geo {
namespace avatarkit {
namespace bmesh {

using bjs::Matrix;
using bjs::Quaternion;
using bjs::Vector3;

constexpr double PI = 3.141592653589793;  // Math.PI
// bike.ts tunables (metres, relative to k = the bike's scale against a 1.75 m rider's)
constexpr int TUBE_SIDES = 10, TUBE_SIDES_SPOKE = 4, TIRE_SIDES = 40, HUB_SIDES = 12, RING_SIDES = 28, SADDLE_SEGMENTS = 12, SPOKES = 8;
constexpr double SEAT_ANGLE = 1.274, HEAD_ANGLE = 1.257;                      // bike.ts:73, :77
constexpr double SEAT_BACK = 0.14, BAR_UP = 0.01, BAR_BACK = 0.02, STEM_DROP = 0.04, STEM_BACK = 0.1, FRONT_OFFSET = 0.045, HEAD_LEN = 0.14;  // :74-82 (times k)
constexpr double FRAME_R = 0.022;                                                // :86

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- data
struct Buf {  // a JS Array of doubles, or a Float32Array (f32: every store rounds)
  std::vector<double> v;
  bool f32 = false;
  void put(size_t i, double x) { v[i] = f32 ? (double)(float)x : x; }
};
struct MeshData {
  Buf pos, nor;
  std::vector<uint32_t> idx;
  size_t vertices() const { return pos.v.size() / 3; }
};

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- maths
// math.vector.pure.js Matrix.RotationAxisToRef :6660 (float32 storage)
inline Matrix rotationAxis(const Vector3& axisIn, double angle) {
  double s = jsSin(-angle), c = jsCos(-angle), c1 = 1 - c;
  Vector3 a = axisIn.normalizeToNew();
  Matrix r;
  float* m = r.m;
  m[0] = (float)(a.x * a.x * c1 + c); m[1] = (float)(a.x * a.y * c1 - a.z * s); m[2] = (float)(a.x * a.z * c1 + a.y * s); m[3] = 0;
  m[4] = (float)(a.y * a.x * c1 + a.z * s); m[5] = (float)(a.y * a.y * c1 + c); m[6] = (float)(a.y * a.z * c1 - a.x * s); m[7] = 0;
  m[8] = (float)(a.z * a.x * c1 - a.y * s); m[9] = (float)(a.z * a.y * c1 + a.x * s); m[10] = (float)(a.z * a.z * c1 + c); m[11] = 0;
  m[12] = 0; m[13] = 0; m[14] = 0; m[15] = 1;
  return r;
}
inline Matrix fromValues(double a0, double a1, double a2, double a3, double a4, double a5, double a6, double a7, double a8, double a9, double a10, double a11, double a12, double a13, double a14, double a15) {
  Matrix r; double v[16] = {a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15};
  for (int i = 0; i < 16; i++) r.m[i] = (float)v[i];
  return r;
}
inline Matrix rotationY(double angle) { double s = jsSin(angle), c = jsCos(angle); return fromValues(c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, 0, 0, 0, 1); }   // :6608
inline Matrix rotationZ(double angle) { double s = jsSin(angle), c = jsCos(angle); return fromValues(c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1); }   // :6633
inline Matrix scalingM(double x, double y, double z) { return fromValues(x, 0, 0, 0, 0, y, 0, 0, 0, 0, z, 0, 0, 0, 0, 1); }
inline Matrix mul(const Matrix& a, const Matrix& b) { Matrix r; a.multiplyToRef(b, r); return r; }
// Matrix.determinant (:5560 DeterminantMatrix cofactor form)
inline double determinant(const Matrix& M) {
  const float* m = M.m;
  double m00 = m[0], m01 = m[1], m02 = m[2], m03 = m[3], m10 = m[4], m11 = m[5], m12 = m[6], m13 = m[7];
  double m20 = m[8], m21 = m[9], m22 = m[10], m23 = m[11], m30 = m[12], m31 = m[13], m32 = m[14], m33 = m[15];
  double det_22_33 = m22 * m33 - m32 * m23, det_21_33 = m21 * m33 - m31 * m23, det_21_32 = m21 * m32 - m31 * m22;
  double det_20_33 = m20 * m33 - m30 * m23, det_20_32 = m20 * m32 - m22 * m30, det_20_31 = m20 * m31 - m30 * m21;
  double cofact_00 = +(m11 * det_22_33 - m12 * det_21_33 + m13 * det_21_32);
  double cofact_01 = -(m10 * det_22_33 - m12 * det_20_33 + m13 * det_20_32);
  double cofact_02 = +(m10 * det_21_33 - m11 * det_20_33 + m13 * det_20_31);
  double cofact_03 = -(m10 * det_21_32 - m11 * det_20_32 + m12 * det_20_31);
  return m00 * cofact_00 + m01 * cofact_01 + m02 * cofact_02 + m03 * cofact_03;
}
// Vector3.TransformCoordinatesFromFloatsToRef :2184 and TransformNormalFromFloatsToRef :2233
inline Vector3 transformCoordinates(double x, double y, double z, const Matrix& M) {
  const float* m = M.m;
  double rx = x * m[0] + y * m[4] + z * m[8] + m[12];
  double ry = x * m[1] + y * m[5] + z * m[9] + m[13];
  double rz = x * m[2] + y * m[6] + z * m[10] + m[14];
  double rw = 1 / (x * m[3] + y * m[7] + z * m[11] + m[15]);
  return Vector3(rx * rw, ry * rw, rz * rw);
}
inline Vector3 transformNormal(double x, double y, double z, const Matrix& M) {
  const float* m = M.m;
  return Vector3(x * m[0] + y * m[4] + z * m[8], x * m[1] + y * m[5] + z * m[9], x * m[2] + y * m[6] + z * m[10]);
}
// Quaternion.RotationYawPitchRollToRef :4938
inline Quaternion yawPitchRoll(double yaw, double pitch, double roll) {
  double halfRoll = roll * 0.5, halfPitch = pitch * 0.5, halfYaw = yaw * 0.5;
  double sinRoll = jsSin(halfRoll), cosRoll = jsCos(halfRoll), sinPitch = jsSin(halfPitch), cosPitch = jsCos(halfPitch), sinYaw = jsSin(halfYaw), cosYaw = jsCos(halfYaw);
  return Quaternion(cosYaw * sinPitch * cosRoll + sinYaw * cosPitch * sinRoll, sinYaw * cosPitch * cosRoll - cosYaw * sinPitch * sinRoll,
                    cosYaw * cosPitch * sinRoll - sinYaw * sinPitch * cosRoll, cosYaw * cosPitch * cosRoll + sinYaw * sinPitch * sinRoll);
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- VertexData
// mesh.vertexData.js ComputeNormals (facet data off), on doubles
inline void computeNormals(const std::vector<double>& positions, const std::vector<uint32_t>& indices, std::vector<double>& normals) {
  normals.assign(positions.size(), 0.0);
  size_t nbFaces = indices.size() / 3;
  for (size_t index = 0; index < nbFaces; index++) {
    size_t v1x = indices[index * 3] * 3, v2x = indices[index * 3 + 1] * 3, v3x = indices[index * 3 + 2] * 3;
    double p1p2x = positions[v1x] - positions[v2x], p1p2y = positions[v1x + 1] - positions[v2x + 1], p1p2z = positions[v1x + 2] - positions[v2x + 2];
    double p3p2x = positions[v3x] - positions[v2x], p3p2y = positions[v3x + 1] - positions[v2x + 1], p3p2z = positions[v3x + 2] - positions[v2x + 2];
    double fx = 1 * (p1p2y * p3p2z - p1p2z * p3p2y), fy = 1 * (p1p2z * p3p2x - p1p2x * p3p2z), fz = 1 * (p1p2x * p3p2y - p1p2y * p3p2x);
    double length = std::sqrt(fx * fx + fy * fy + fz * fz);
    length = length == 0 ? 1.0 : length;
    fx /= length; fy /= length; fz /= length;
    normals[v1x] += fx; normals[v1x + 1] += fy; normals[v1x + 2] += fz;
    normals[v2x] += fx; normals[v2x + 1] += fy; normals[v2x + 2] += fz;
    normals[v3x] += fx; normals[v3x + 1] += fy; normals[v3x + 2] += fz;
  }
  for (size_t index = 0; index < normals.size() / 3; index++) {
    double x = normals[index * 3], y = normals[index * 3 + 1], z = normals[index * 3 + 2];
    double length = std::sqrt(x * x + y * y + z * z);
    length = length == 0 ? 1.0 : length;
    x /= length; y /= length; z /= length;
    normals[index * 3] = x; normals[index * 3 + 1] = y; normals[index * 3 + 2] = z;
  }
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Path3D
struct Path3D {  // math.path.js:416, the parts CreateTube reads (tangents, normals); raw = false, alignTangentsWithPath = false, no first normal
  std::vector<Vector3> curve, tangents, normals, binormals;
  std::vector<double> distances;
  static bool withinEpsilon(double a, double b, double eps) { return std::fabs(a - b) <= eps; }
  Vector3 firstNonNull(size_t index) const {
    size_t i = 1;
    Vector3 v = curve[index + i].subtract(curve[index]);
    while (v.length() == 0 && index + i + 1 < curve.size()) { i++; v = curve[index + i].subtract(curve[index]); }
    return v;
  }
  Vector3 lastNonNull(size_t index) const {
    size_t i = 1;
    Vector3 v = curve[index].subtract(curve[index - i]);
    while (v.length() == 0 && index > i) { i++; v = curve[index].subtract(curve[index - i]); }
    return v;
  }
  static Vector3 normalVector(const Vector3& vt) {  // :726, va undefined
    double tgl = vt.length();
    if (tgl == 0.0) tgl = 1.0;
    Vector3 point;
    constexpr double EPS = 0.001;  // Epsilon
    if (!withinEpsilon(std::fabs(vt.y) / tgl, 1.0, EPS)) point = Vector3(0.0, -1.0, 0.0);
    else if (!withinEpsilon(std::fabs(vt.x) / tgl, 1.0, EPS)) point = Vector3(1.0, 0.0, 0.0);
    else if (!withinEpsilon(std::fabs(vt.z) / tgl, 1.0, EPS)) point = Vector3(0.0, 0.0, 1.0);
    else point = Vector3::Zero();
    Vector3 n = Vector3::Cross(vt, point);
    n.normalize();
    return n;
  }
  explicit Path3D(const std::vector<Vector3>& path) : curve(path) {  // :447, _compute :638
    size_t l = curve.size();
    if (l < 2) return;
    tangents.assign(l, Vector3()); normals.assign(l, Vector3()); binormals.assign(l, Vector3()); distances.assign(l, 0);
    tangents[0] = firstNonNull(0); tangents[0].normalize();
    tangents[l - 1] = curve[l - 1].subtract(curve[l - 2]); tangents[l - 1].normalize();
    const Vector3 tg0 = tangents[0];
    normals[0] = normalVector(tg0); normals[0].normalize();
    binormals[0] = Vector3::Cross(tg0, normals[0]); binormals[0].normalize();
    distances[0] = 0.0;
    for (size_t i = 1; i < l; i++) {
      Vector3 prev = lastNonNull(i);
      if (i < l - 1) {
        Vector3 cur = firstNonNull(i);
        tangents[i] = prev.add(cur);
        tangents[i].normalize();
      }
      distances[i] = distances[i - 1] + curve[i].subtract(curve[i - 1]).length();
      Vector3 curTang = tangents[i], prevBinor = binormals[i - 1];
      normals[i] = Vector3::Cross(prevBinor, curTang);
      if (normals[i].length() == 0) normals[i] = normals[i - 1];
      else normals[i].normalize();
      binormals[i] = Vector3::Cross(curTang, normals[i]);
      binormals[i].normalize();
    }
  }
};

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- builders
// CreateRibbon vertex data for closePath = true, closeArray = false (ribbonBuilder.pure.js:12, no UVs); positions/normals are doubles until the final Float32Array
inline MeshData ribbonClosed(const std::vector<std::vector<Vector3>>& pathArray) {
  std::vector<double> positions;
  std::vector<uint32_t> indices;
  std::vector<int> lg, idx;
  int idc = 0;
  size_t P = pathArray.size();
  for (size_t p = 0; p < P; p++) {
    const auto& path = pathArray[p];
    int l = (int)path.size();
    for (int j = 0; j < l; j++) { positions.push_back(path[j].x); positions.push_back(path[j].y); positions.push_back(path[j].z); }
    positions.push_back(path[0].x); positions.push_back(path[0].y); positions.push_back(path[0].z);  // the extra hidden vertex
    lg.push_back(l + 1);
    idx.push_back(idc);
    idc += l + 1;
  }
  int p = 0, pi = 0;
  int l1 = lg[p] - 1, l2 = lg[p + 1] - 1;
  int mn = l1 < l2 ? l1 : l2;
  int shft = idx[1] - idx[0];
  int path1nb = (int)lg.size() - 1;
  while (pi <= mn && p < path1nb) {
    indices.push_back(pi); indices.push_back(pi + shft); indices.push_back(pi + 1);
    indices.push_back(pi + shft + 1); indices.push_back(pi + 1); indices.push_back(pi + shft);
    pi += 1;
    if (pi == mn) {
      p++;
      if (p >= path1nb) break;
      shft = idx[p + 1] - idx[p];
      l1 = lg[p] - 1; l2 = lg[p + 1] - 1;
      pi = idx[p];
      mn = l1 < l2 ? l1 + pi : l2 + pi;
    }
  }
  std::vector<double> normals;
  computeNormals(positions, indices, normals);
  for (size_t q = 0; q < P; q++) {  // the first and last vertex of each ring take their average
    size_t indexFirst = (size_t)idx[q] * 3, indexLast = q + 1 < P ? (size_t)(idx[q + 1] - 1) * 3 : normals.size() - 3;
    normals[indexFirst] = (normals[indexFirst] + normals[indexLast]) * 0.5;
    normals[indexFirst + 1] = (normals[indexFirst + 1] + normals[indexLast + 1]) * 0.5;
    normals[indexFirst + 2] = (normals[indexFirst + 2] + normals[indexLast + 2]) * 0.5;
    double l = std::sqrt(normals[indexFirst] * normals[indexFirst] + normals[indexFirst + 1] * normals[indexFirst + 1] + normals[indexFirst + 2] * normals[indexFirst + 2]);
    normals[indexFirst] /= l; normals[indexFirst + 1] /= l; normals[indexFirst + 2] /= l;
    normals[indexLast] = normals[indexFirst]; normals[indexLast + 1] = normals[indexFirst + 1]; normals[indexLast + 2] = normals[indexFirst + 2];
  }
  MeshData d;
  d.pos.f32 = d.nor.f32 = true;
  d.pos.v.resize(positions.size()); d.nor.v.resize(normals.size());
  for (size_t i = 0; i < positions.size(); i++) { d.pos.v[i] = (double)(float)positions[i]; d.nor.v[i] = (double)(float)normals[i]; }
  d.idx = std::move(indices);
  return d;
}

// tubeBuilder.pure.js CreateTube: a straight or bent path, constant radius, cap 0 = NO_CAP, 3 = CAP_ALL
inline MeshData createTube(const std::vector<Vector3>& path, double radius, int tessellation, bool capAll) {
  Path3D path3D(path);
  const double pi2 = PI * 2;
  const double step = (pi2 / tessellation) * 1.0;  // arc = 1
  std::vector<std::vector<Vector3>> circlePaths(path.size() + (capAll ? 4 : 0));
  size_t index = capAll ? 2 : 0;
  for (size_t i = 0; i < path.size(); i++) {
    std::vector<Vector3> circle(tessellation);
    for (int t = 0; t < tessellation; t++) {
      Matrix R = rotationAxis(path3D.tangents[i], step * t);
      Vector3 rotated = transformCoordinates(path3D.normals[i].x, path3D.normals[i].y, path3D.normals[i].z, R);
      rotated.scaleInPlace(radius).addInPlace(path[i]);
      circle[t] = rotated;
    }
    circlePaths[index] = circle;
    index++;
  }
  if (capAll) {
    circlePaths[0] = std::vector<Vector3>(tessellation, path[0]);
    circlePaths[1] = circlePaths[2];
    circlePaths[index] = circlePaths[index - 1];
    circlePaths[index + 1] = std::vector<Vector3>(tessellation, path[path.size() - 1]);
  }
  return ribbonClosed(circlePaths);
}

// torusBuilder.pure.js CreateTorusVertexData (plain arrays)
inline MeshData createTorus(double diameter, double thickness, int tessellation) {
  MeshData d;
  int stride = tessellation + 1;
  for (int i = 0; i <= tessellation; i++) {
    double outerAngle = (i * PI * 2.0) / tessellation - PI / 2.0;
    Matrix transform = mul(Matrix::Translation(diameter / 2.0, 0, 0), rotationY(outerAngle));
    for (int j = 0; j <= tessellation; j++) {
      double innerAngle = (j * PI * 2.0) / tessellation + PI;
      double dx = jsCos(innerAngle), dy = jsSin(innerAngle);
      Vector3 normal(dx, dy, 0);
      Vector3 position = normal.scale(thickness / 2);
      Vector3 p = transformCoordinates(position.x, position.y, position.z, transform);
      Vector3 n = transformNormal(normal.x, normal.y, normal.z, transform);
      d.pos.v.insert(d.pos.v.end(), {p.x, p.y, p.z});
      d.nor.v.insert(d.nor.v.end(), {n.x, n.y, n.z});
      int nextI = (i + 1) % stride, nextJ = (j + 1) % stride;
      d.idx.push_back(i * stride + j); d.idx.push_back(i * stride + nextJ); d.idx.push_back(nextI * stride + j);
      d.idx.push_back(i * stride + nextJ); d.idx.push_back(nextI * stride + nextJ); d.idx.push_back(nextI * stride + j);
    }
  }
  return d;
}

// cylinderBuilder.pure.js CreateCylinderVertexData: diameterTop = diameterBottom, one subdivision, both caps, no arc/enclose/rings
inline MeshData createCylinder(double diameter, double height, int tessellation) {
  MeshData d;
  double diameterTop = diameter, diameterBottom = diameter;
  const int subdivisions = 1;
  const double angleStep = (PI * 2 * 1.0) / tessellation;
  const double tan = (diameterBottom - diameterTop) / 2 / height;
  Vector3 ringVertex, ringNormal;
  for (int i = 0; i <= subdivisions; i++) {
    double h = (double)i / subdivisions;
    double radius = (h * (diameterTop - diameterBottom) + diameterBottom) / 2;
    for (int j = 0; j <= tessellation; j++) {
      double angle = j * angleStep;
      ringVertex.x = jsCos(-angle) * radius;
      ringVertex.y = -height / 2 + h * height;
      ringVertex.z = jsSin(-angle) * radius;
      ringNormal.x = ringVertex.x;
      ringNormal.z = ringVertex.z;
      ringNormal.y = std::sqrt(ringNormal.x * ringNormal.x + ringNormal.z * ringNormal.z) * tan;
      ringNormal.normalize();
      d.pos.v.insert(d.pos.v.end(), {ringVertex.x, ringVertex.y, ringVertex.z});
      d.nor.v.insert(d.nor.v.end(), {ringNormal.x, ringNormal.y, ringNormal.z});
    }
  }
  const int e = tessellation;
  int i = 0;
  for (int s = 0; s < subdivisions; s++) {
    for (int j = 0; j < tessellation; j++) {
      int i0 = i * (e + 1) + j, i1 = (i + 1) * (e + 1) + j, i2 = i * (e + 1) + (j + 1), i3 = (i + 1) * (e + 1) + (j + 1);
      d.idx.push_back(i0); d.idx.push_back(i1); d.idx.push_back(i2);
      d.idx.push_back(i3); d.idx.push_back(i2); d.idx.push_back(i1);
    }
    i = i + 1;
  }
  for (int cap = 0; cap < 2; cap++) {  // bottom (false) then top (true)
    bool isTop = cap == 1;
    double radius = isTop ? diameterTop / 2 : diameterBottom / 2;
    uint32_t vbase = (uint32_t)(d.pos.v.size() / 3);
    double offset = isTop ? height / 2 : -height / 2;
    d.pos.v.insert(d.pos.v.end(), {0.0, offset, 0.0});
    d.nor.v.insert(d.nor.v.end(), {0.0, isTop ? 1.0 : -1.0, 0.0});
    for (int k = 0; k <= tessellation; k++) {
      double angle = (PI * 2 * k * 1.0) / tessellation;
      double c = jsCos(-angle), sn = jsSin(-angle);
      d.pos.v.insert(d.pos.v.end(), {c * radius, offset, sn * radius});
      d.nor.v.insert(d.nor.v.end(), {0.0, isTop ? 1.0 : -1.0, 0.0});
    }
    for (int k = 0; k < tessellation; k++) {
      if (!isTop) { d.idx.push_back(vbase); d.idx.push_back(vbase + (k + 1)); d.idx.push_back(vbase + (k + 2)); }
      else { d.idx.push_back(vbase); d.idx.push_back(vbase + (k + 2)); d.idx.push_back(vbase + (k + 1)); }
    }
  }
  return d;
}

// sphereBuilder.pure.js CreateSphereVertexData (full sphere, arc = slice = 1)
inline MeshData createSphere(double diameter, int segments) {
  MeshData d;
  Vector3 radius(diameter / 2, diameter / 2, diameter / 2);
  int totalZ = 2 + segments, totalY = 2 * totalZ;
  for (int z = 0; z <= totalZ; z++) {
    double normalizedZ = (double)z / totalZ;
    double angleZ = normalizedZ * PI * 1.0;
    for (int y = 0; y <= totalY; y++) {
      double normalizedY = (double)y / totalY;
      double angleY = normalizedY * PI * 2 * 1.0;
      Matrix rotZ = rotationZ(-angleZ), rotY = rotationY(angleY);
      Vector3 afterRotZ = transformCoordinates(0, 1, 0, rotZ);  // Vector3.Up()
      Vector3 complete = transformCoordinates(afterRotZ.x, afterRotZ.y, afterRotZ.z, rotY);
      Vector3 vertex(complete.x * radius.x, complete.y * radius.y, complete.z * radius.z);
      Vector3 normal(complete.x / radius.x, complete.y / radius.y, complete.z / radius.z);
      normal.normalize();
      d.pos.v.insert(d.pos.v.end(), {vertex.x, vertex.y, vertex.z});
      d.nor.v.insert(d.nor.v.end(), {normal.x, normal.y, normal.z});
    }
    if (z > 0) {
      uint32_t verticesCount = (uint32_t)(d.pos.v.size() / 3);
      for (uint32_t first = verticesCount - 2 * (totalY + 1); first + totalY + 2 < verticesCount; first++) {
        d.idx.push_back(first); d.idx.push_back(first + 1); d.idx.push_back(first + totalY + 1);
        d.idx.push_back(first + totalY + 1); d.idx.push_back(first + 1); d.idx.push_back(first + totalY + 2);
      }
    }
  }
  return d;
}

// boxBuilder.pure.js CreateBoxVertexData (not wrapped)
inline MeshData createBox(double width, double height, double depth) {
  static const int baseIdx[36] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7, 8, 9, 10, 8, 10, 11, 12, 13, 14, 12, 14, 15, 16, 17, 18, 16, 18, 19, 20, 21, 22, 20, 22, 23};
  static const int normals[72] = {0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0,
                                  0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0};
  static const int basePositions[72] = {1, -1, 1, -1, -1, 1, -1, 1, 1, 1, 1, 1, 1, 1, -1, -1, 1, -1, -1, -1, -1, 1, -1, -1, 1, 1, -1, 1, -1, -1, 1, -1, 1, 1, 1, 1, -1, 1, 1, -1, -1, 1, -1, -1, -1,
                                        -1, 1, -1, -1, 1, 1, -1, 1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1, 1, -1, -1, -1, -1, -1, -1, -1, 1};
  MeshData d;
  double scale[3] = {width / 2, height / 2, depth / 2};
  for (int i = 0; i < 72; i++) { d.pos.v.push_back(basePositions[i] * scale[i % 3]); d.nor.v.push_back(normals[i]); }
  for (int i = 0; i < 36; i++) d.idx.push_back(baseIdx[i]);
  return d;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- nodes
struct Node {
  std::string name;
  int parent = -1;
  std::vector<int> children;
  bool isMesh = false;
  int material = -1;
  Vector3 position, rotation, scaling{1, 1, 1};
  bool hasQuat = false;
  Quaternion quat{0, 0, 0, 1};
  bool usePivot = false;
  Matrix pivot, pivotInverse;
  MeshData data;
  Matrix world = Matrix::Identity();
};

struct Tree {
  std::vector<Node> nodes;
  int add(const std::string& name, bool isMesh, int parent = -1) {
    Node n; n.name = name; n.isMesh = isMesh;
    nodes.push_back(std::move(n));
    int id = (int)nodes.size() - 1;
    if (parent >= 0) setParent(id, parent);
    return id;
  }
  void setParent(int child, int parent) { nodes[child].parent = parent; nodes[parent].children.push_back(child); }
  // transformNode.setPivotPoint (LOCAL): the pivot matrix is the translation to the origin, post-multiplied back
  void setPivotPoint(int id, const Vector3& p) {
    Node& n = nodes[id];
    n.pivot = Matrix::Translation(-p.x, -p.y, -p.z);
    n.usePivot = true;
    n.pivot.invertToRef(n.pivotInverse);
  }
  // TransformNode.computeWorldMatrix(true) :926 (force: parents first)
  const Matrix& computeWorld(int id) {
    Node& n = nodes[id];
    if (n.parent >= 0) computeWorld(n.parent);
    Vector3 scaling(n.scaling.x * 1, n.scaling.y * 1, n.scaling.z * 1);  // scalingDeterminant = 1
    Quaternion rot = n.hasQuat ? n.quat : yawPitchRoll(n.rotation.y, n.rotation.x, n.rotation.z);
    Matrix local;
    if (n.usePivot) {
      Matrix scaleMatrix = scalingM(scaling.x, scaling.y, scaling.z), rotationMatrix;
      Matrix::FromQuaternionToRef(rot.x, rot.y, rot.z, rot.w, rotationMatrix);
      Matrix t4 = mul(n.pivot, scaleMatrix);
      local = mul(t4, rotationMatrix);
      local = mul(local, n.pivotInverse);
      local.m[12] += (float)n.position.x; local.m[13] += (float)n.position.y; local.m[14] += (float)n.position.z;  // addTranslationFromFloats
    } else {
      Matrix::ComposeToRef(scaling, rot.x, rot.y, rot.z, rot.w, n.position, local);
    }
    if (n.parent >= 0) local.multiplyToRef(nodes[n.parent].world, n.world);
    else n.world = local;
    return n.world;
  }
  // getChildMeshes(false): depth-first, in the order the children were parented
  void descendantMeshes(int id, std::vector<int>& out) const {
    for (int c : nodes[id].children) {
      if (nodes[c].isMesh) out.push_back(c);
      descendantMeshes(c, out);
    }
  }
};

// Mesh.MergeMeshes(meshes, ...) -> its vertex data (mesh.pure.js:4117, VertexData._mergeCoroutine :446, _MergeElement :757). Each source is moved by its world matrix; the result's array type follows the first.
inline MeshData mergeMeshes(Tree& tree, const std::vector<int>& meshes) {
  MeshData out;
  const Node& first = tree.nodes[meshes[0]];
  bool f32 = first.data.pos.f32;
  out.pos.f32 = f32; out.nor.f32 = first.data.nor.f32;
  size_t totalIdx = 0;
  for (int m : meshes) totalIdx += tree.nodes[m].data.idx.size();
  out.idx.resize(totalIdx);
  size_t idxOff = 0, vOff = 0;
  bool firstMesh = true;
  for (int m : meshes) {
    Node& n = tree.nodes[m];
    const Matrix& w = tree.computeWorld(m);
    bool flip = determinant(w) < 0;
    for (size_t i = 0; i < n.data.idx.size(); i++) out.idx[idxOff + i] = n.data.idx[i] + (firstMesh ? 0u : (uint32_t)vOff);
    if (flip && (!firstMesh || meshes.size() > 1))
      for (size_t i = 0; i < n.data.idx.size(); i += 3) std::swap(out.idx[idxOff + i + 1], out.idx[idxOff + i + 2]);
    size_t nv = n.data.pos.v.size();
    out.pos.v.resize(out.pos.v.size() + nv); out.nor.v.resize(out.nor.v.size() + n.data.nor.v.size());
    for (size_t i = 0; i < nv; i += 3) {  // copy into the merged array's type, then transform in that type
      double x = n.data.pos.v[i], y = n.data.pos.v[i + 1], z = n.data.pos.v[i + 2];
      if (f32) { x = (float)x; y = (float)y; z = (float)z; }
      Vector3 p = transformCoordinates(x, y, z, w);
      size_t o = vOff * 3 + i;
      out.pos.put(o, p.x); out.pos.put(o + 1, p.y); out.pos.put(o + 2, p.z);
      double nx = n.data.nor.v[i], ny = n.data.nor.v[i + 1], nz = n.data.nor.v[i + 2];
      if (out.nor.f32) { nx = (float)nx; ny = (float)ny; nz = (float)nz; }
      Vector3 q = transformNormal(nx, ny, nz, w);
      out.nor.put(o, q.x); out.nor.put(o + 1, q.y); out.nor.put(o + 2, q.z);
    }
    idxOff += n.data.idx.size();
    vOff += nv / 3;
    firstMesh = false;
  }
  return out;
}
// Mesh.bakeTransformIntoVertices(transform) :2550
inline void bakeTransformIntoVertices(MeshData& d, const Matrix& t) {
  for (size_t i = 0; i < d.pos.v.size(); i += 3) {
    Vector3 p = transformCoordinates(d.pos.v[i], d.pos.v[i + 1], d.pos.v[i + 2], t);
    d.pos.put(i, p.x); d.pos.put(i + 1, p.y); d.pos.put(i + 2, p.z);
  }
  for (size_t i = 0; i < d.nor.v.size(); i += 3) {
    Vector3 q = transformNormal(d.nor.v[i], d.nor.v[i + 1], d.nor.v[i + 2], t);
    q.normalize();
    d.nor.put(i, q.x); d.nor.put(i + 1, q.y); d.nor.put(i + 2, q.z);
  }
  if (determinant(t) < 0)
    for (size_t i = 0; i < d.idx.size(); i += 3) std::swap(d.idx[i + 1], d.idx[i + 2]);
}

// Color3.FromHexString: ints / 255
inline std::array<double, 3> colorFromHex(const std::string& hex) {
  if (hex.size() != 7 || hex[0] != '#') return {0, 0, 0};
  auto h = [&](int o) { return (double)std::stoi(hex.substr(o, 2), nullptr, 16); };
  return {h(1) / 255.0, h(3) / 255.0, h(5) / 255.0};
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Bike
struct BikeMaterial { std::string name; std::array<double, 3> diffuse; double spec, power; };
struct BikeOptions {
  std::string name = "bike", color = "#ff4d6d", accent = "#ffffff";
  int tireSides = TIRE_SIDES;  // tunable (bike.ts:119 is 40): the Godot crowd's cyclists use fewer, the golden the TS value
};

struct Bike {  // bike.ts:17
  Tree t;
  BikeFit fit;
  int root = 0, crankNode = 0, steerNode = 0;
  std::vector<int> pedals, wheels;
  Vector3 steerAxis;
  std::vector<BikeMaterial> mats;  // 0 frame, 1 accent, 2 dark, 3 metal (creation order = Babylon's uniqueId order)
  double wheelAngle = 0;

  int tube(const std::string& name, const std::string& id, const Vector3& a, const Vector3& b, double r, int mat, int parent) {
    int m = t.add(name + "." + id, true, -1);
    t.nodes[m].data = createTube({a, b}, r, TUBE_SIDES, true);
    t.nodes[m].material = mat;
    t.setParent(m, parent);
    return m;
  }
  int addMesh(const std::string& name, MeshData d, int mat, int parent) {
    int m = t.add(name, true, -1);
    t.nodes[m].data = std::move(d);
    t.nodes[m].material = mat;
    t.setParent(m, parent);
    return m;
  }

  Bike(const BikeFit& fitIn, const BikeOptions& opts = {}) : fit(fitIn) {  // bike.ts:34
    const std::string& name = opts.name;
    const double k = fit.k;
    root = t.add(name, false);
    mats = {{name + ".frame", colorFromHex(opts.color), 0.6, 64}, {name + ".accent", colorFromHex(opts.accent), 0.4, 48}, {name + ".dark", {0.08, 0.08, 0.1}, 0.15, 16},
            {name + ".metal", {0.72, 0.74, 0.78}, 0.9, 96}};
    const int FRAME = 0, ACCENT = 1, DARK = 2, METAL = 3;
    const double R = fit.wheelRadius;
    Vector3 rear(0, R, fit.rearZ);
    Vector3 bb = fit.bb;
    Vector3 seatDir(0, jsSin(SEAT_ANGLE), -jsCos(SEAT_ANGLE));
    Vector3 seatCluster = bb.add(seatDir.scale(Vector3::Distance(bb, fit.saddle) - SEAT_BACK * k));
    Vector3 bar(0, fit.grip.y + BAR_UP * k, fit.grip.z - BAR_BACK * k);
    Vector3 headTop = bar.add(Vector3(0, -STEM_DROP * k, -STEM_BACK * k));
    Vector3 steer(0, -jsSin(HEAD_ANGLE), jsCos(HEAD_ANGLE));
    double tAxle = (headTop.y - R) / jsSin(HEAD_ANGLE);
    Vector3 front = headTop.add(steer.scale(tAxle)).add(Vector3(0, 0, FRONT_OFFSET * k));
    Vector3 headBottom = headTop.add(steer.scale(HEAD_LEN * k));
    steerNode = t.add(name + ".steer", false, root);
    t.setPivotPoint(steerNode, headTop);
    steerAxis = steer.scale(-1);
    const int turns = steerNode;

    const double fr = FRAME_R * k;
    tube(name, "seatTube", bb, seatCluster, fr, FRAME, root);
    tube(name, "topTube", seatCluster, headTop.add(steer.scale(0.02 * k)), fr * 0.9, FRAME, root);
    tube(name, "downTube", bb, headBottom, fr * 1.15, FRAME, root);
    tube(name, "headTube", headTop.add(steer.scale(-0.01 * k)), headBottom.add(steer.scale(0.01 * k)), fr * 1.2, ACCENT, root);
    for (int sx : {-1, 1}) {
      Vector3 r = rear.add(Vector3(sx * 0.065 * k, 0, 0));
      tube(name, "chainstay" + std::to_string(sx), bb.add(Vector3(sx * 0.03 * k, 0, 0)), r, fr * 0.55, FRAME, root);
      tube(name, "seatstay" + std::to_string(sx), seatCluster.add(Vector3(sx * 0.015 * k, 0, 0)), r, fr * 0.5, FRAME, root);
      Vector3 f = front.add(Vector3(sx * 0.055 * k, 0, 0));
      tube(name, "fork" + std::to_string(sx), headBottom.add(Vector3(sx * 0.02 * k, 0, 0)), f, fr * 0.6, FRAME, turns);
    }
    tube(name, "seatpost", seatCluster, fit.saddle.add(Vector3(0, -0.025 * k, 0.01 * k)), fr * 0.6, METAL, root);
    int saddle = addMesh(name + ".saddle", createSphere(1, SADDLE_SEGMENTS), DARK, root);
    t.nodes[saddle].scaling.set(0.085 * k, 0.045 * k, 0.26 * k);
    t.nodes[saddle].position.copyFrom(fit.saddle.add(Vector3(0, -0.012 * k, 0.03 * k)));
    tube(name, "stem", headTop, bar, fr * 0.7, METAL, turns);
    const double gx = fit.grip.x;
    const double ext = 0.055 * k;
    std::vector<Vector3> barPath = {
        Vector3(-gx - ext, fit.grip.y, fit.grip.z), Vector3(-gx, fit.grip.y, fit.grip.z), Vector3(-gx * 0.7, bar.y, bar.z - 0.005 * k), Vector3(-gx * 0.3, bar.y, bar.z),
        Vector3(gx * 0.3, bar.y, bar.z), Vector3(gx * 0.7, bar.y, bar.z - 0.005 * k), Vector3(gx, fit.grip.y, fit.grip.z), Vector3(gx + ext, fit.grip.y, fit.grip.z)};
    addMesh(name + ".bar", createTube(barPath, 0.012 * k, TUBE_SIDES, true), METAL, turns);
    for (int sx : {-1, 1}) {
      Vector3 g(sx * gx, fit.grip.y, fit.grip.z);
      tube(name, "grip" + std::to_string(sx), g.add(Vector3(-0.045 * k, 0, 0)), g.add(Vector3(0.05 * k, 0, 0)), 0.016 * k, DARK, turns);
    }

    for (int wi = 0; wi < 2; wi++) {  // 'rear', 'front'
      const std::string id = wi == 0 ? "rear" : "front";
      const Vector3& c = wi == 0 ? rear : front;
      int w = t.add(name + "." + id + "Wheel", false);
      t.setParent(w, wi == 1 ? steerNode : root);
      t.nodes[w].position.copyFrom(c);
      int tire = addMesh(name + "." + id + "Tire", createTorus(2 * R - 0.03 * k, 0.036 * k, opts.tireSides), DARK, w);
      t.nodes[tire].rotation.z = PI / 2;
      int rim = addMesh(name + "." + id + "Rim", createTorus(2 * R - 0.075 * k, 0.016 * k, opts.tireSides), ACCENT, w);
      t.nodes[rim].rotation.z = PI / 2;
      int hub = addMesh(name + "." + id + "Hub", createCylinder(0.04 * k, 0.1 * k, HUB_SIDES), METAL, w);
      t.nodes[hub].rotation.z = PI / 2;
      std::vector<int> spokes;
      for (int i = 0; i < SPOKES; i++) {
        double a = ((double)i / 8) * PI * 2;
        Vector3 tip = Vector3(0, jsCos(a), jsSin(a)).scale(R - 0.04 * k);
        int s = t.add(name + ".spoke", true, -1);
        t.nodes[s].data = createTube({Vector3(0, 0, 0), tip}, 0.0035 * k, TUBE_SIDES_SPOKE, false);
        spokes.push_back(s);
      }
      MeshData merged = mergeMeshes(t, spokes);
      addMesh(name + ".spoke_merged", std::move(merged), METAL, w);
      wheels.push_back(w);
    }

    int ring = addMesh(name + ".ring", createCylinder(0.19 * k, 0.008 * k, RING_SIDES), METAL, root);
    t.nodes[ring].rotation.z = PI / 2;
    t.nodes[ring].position.copyFrom(bb.add(Vector3(0.05 * k, 0, 0)));
    tube(name, "chain", bb.add(Vector3(0.05 * k, 0.095 * k, 0)), rear.add(Vector3(0.05 * k, 0.05 * k, 0)), 0.005 * k, DARK, root);
    tube(name, "chain2", bb.add(Vector3(0.05 * k, -0.095 * k, 0)), rear.add(Vector3(0.05 * k, -0.05 * k, 0)), 0.005 * k, DARK, root);
    crankNode = t.add(name + ".crank", false, root);
    t.nodes[crankNode].position.copyFrom(bb);
    tube(name, "axle", Vector3(-fit.qFactor + 0.03 * k, 0, 0), Vector3(fit.qFactor - 0.03 * k, 0, 0), 0.012 * k, METAL, crankNode);
    for (int sx : {-1, 1}) {
      double up = sx > 0 ? 1 : -1;
      double x = sx * (fit.qFactor - 0.035 * k);
      tube(name, "crank" + std::to_string(sx), Vector3(x, 0, 0), Vector3(x, up * fit.crank, 0), 0.011 * k, METAL, crankNode);
      int pedal = t.add(name + ".pedalNode" + std::to_string(sx), false, crankNode);
      t.nodes[pedal].position.set(sx * fit.qFactor, up * fit.crank, 0);
      int box = addMesh(name + ".pedal" + std::to_string(sx), createBox(0.09 * k, 0.018 * k, 0.075 * k), DARK, pedal);
      t.nodes[box].position.x = sx * 0.01 * k;
      pedals.push_back(pedal);
    }
  }

  // bike.ts:157 update(crank, distance)
  void update(double crank, double distance) {
    t.nodes[crankNode].rotation.x = crank;
    for (int p : pedals) t.nodes[p].rotation.x = -crank;
    wheelAngle = std::fmod(wheelAngle + distance / fit.wheelRadius, PI * 2);
    for (int w : wheels) t.nodes[w].rotation.x = wheelAngle;
  }
  // bike.ts:171 steer(angle): the quaternion about the head tube's raked axis
  void steer(double angle) {
    Node& n = t.nodes[steerNode];
    n.hasQuat = true;
    n.quat = Quaternion::RotationAxis(steerAxis, angle);
  }
  std::vector<int> getMeshes() const { std::vector<int> o; t.descendantMeshes(root, o); return o; }
};

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------- consumers
// crowd-baked.ts variant() + mergedVariant()'s prop loop (MERGE_PARTS): the bike with its cranks level (update(PI/2, 0)), every mesh in getMeshes order grouped by material (first seen first),
// each mesh's float32 positions and normals moved by its world matrix (normals normalised), colour = the material's diffuse, part = frame for the '.frame' material else plain.
inline std::vector<MergeSource> crowdBikeProps(Bike& bike) {
  bike.update(PI / 2, 0);
  std::vector<int> meshes = bike.getMeshes();
  std::vector<int> matOrder;
  for (int m : meshes) {
    int mat = bike.t.nodes[m].material;
    bool seen = false;
    for (int q : matOrder) seen = seen || q == mat;
    if (!seen) matOrder.push_back(mat);
  }
  std::vector<MergeSource> out;
  for (int mat : matOrder) {
    bool frame = bike.mats[mat].name.size() >= 6 && bike.mats[mat].name.compare(bike.mats[mat].name.size() - 6, 6, ".frame") == 0;
    for (int m : meshes) {
      Node& n = bike.t.nodes[m];
      if (n.material != mat) continue;
      const Matrix& w = bike.t.computeWorld(m);
      MergeSource s;
      size_t nv = n.data.pos.v.size() / 3;
      s.positions.resize(nv * 3); s.normals.resize(nv * 3);
      for (size_t v = 0; v < nv * 3; v += 3) {
        Vector3 p = transformCoordinates((float)n.data.pos.v[v], (float)n.data.pos.v[v + 1], (float)n.data.pos.v[v + 2], w);
        Vector3 q = transformNormal((float)n.data.nor.v[v], (float)n.data.nor.v[v + 1], (float)n.data.nor.v[v + 2], w);
        q.normalize();
        s.positions[v] = (float)p.x; s.positions[v + 1] = (float)p.y; s.positions[v + 2] = (float)p.z;
        s.normals[v] = (float)q.x; s.normals[v + 1] = (float)q.y; s.normals[v + 2] = (float)q.z;
      }
      s.indices.assign(n.data.idx.begin(), n.data.idx.end());
      s.colour = {bike.mats[mat].diffuse[0], bike.mats[mat].diffuse[1], bike.mats[mat].diffuse[2]};
      s.part = frame ? P_FRAME : P_PLAIN;
      out.push_back(std::move(s));
    }
  }
  return out;
}

// rider.ts mergeBike(): the meshes grouped by the node they hang from (first seen first), each group of two or more sorted by material (stable) and merged by Mesh.MergeMeshes, then baked
// back into the node's own frame. A lone mesh stays as built. `node` is the transform node the part rides; `vertexMaterial` is per vertex.
struct RiderPart {
  int node = -1;
  MeshData d;
  std::vector<int> vertexMaterial;
  bool merged = false;
  int mesh = -1;  // a lone mesh: its node index (the mesh's own position/rotation/scaling still apply)
};
inline std::vector<RiderPart> riderBikeParts(Bike& bike) {
  std::vector<int> groupOrder;
  std::map<int, std::vector<int>> groups;
  for (int m : bike.getMeshes()) {
    int p = bike.t.nodes[m].parent;
    if (!groups.count(p)) groupOrder.push_back(p);
    groups[p].push_back(m);
  }
  std::vector<RiderPart> out;
  for (int node : groupOrder) {
    std::vector<int> ms = groups[node];
    RiderPart part;
    part.node = node;
    if (ms.size() < 2) {
      part.mesh = ms[0]; part.d = bike.t.nodes[ms[0]].data;
      part.vertexMaterial.assign(part.d.vertices(), bike.t.nodes[ms[0]].material);
      out.push_back(std::move(part));
      continue;
    }
    // refreshDown(node)
    std::vector<int> chain;
    for (int p = node; p >= 0; p = bike.t.nodes[p].parent) chain.push_back(p);
    for (int i = (int)chain.size() - 1; i >= 0; i--) bike.t.computeWorld(chain[i]);
    std::stable_sort(ms.begin(), ms.end(), [&](int a, int b) { return bike.t.nodes[a].material < bike.t.nodes[b].material; });
    part.d = mergeMeshes(bike.t, ms);
    for (int m : ms) part.vertexMaterial.insert(part.vertexMaterial.end(), bike.t.nodes[m].data.vertices(), bike.t.nodes[m].material);
    Matrix inv;
    bike.t.computeWorld(node);
    bike.t.nodes[node].world.invertToRef(inv);
    bakeTransformIntoVertices(part.d, inv);
    part.merged = true;
    out.push_back(std::move(part));
  }
  return out;
}

}  // namespace bmesh
}  // namespace avatarkit
}  // namespace geo
