// aircraft.hpp — src/render/aircraft-models.ts (the ten model builders) and src/render/aircraft.ts (the sky's traffic: airliners, helicopters, float planes,
// light planes, the airship, hot-air balloons, flocks and soaring birds), engine-free.
// The TS draws each craft as one instance of a shared mesh (a Pool: thin-instance matrices + a colour). Here a Pool is the same list: Aircraft::pool(p) holds
// the instances of the last update() (matrix in Babylon's row-vector layout, rounded to float as Babylon's Float32Array does, and the livery colour), and the
// Godot side (sky_life_port.cpp) turns them into MultiMesh transforms. The camera, the ground and the roofs are injected (Cam, surfaceAt, roofAt).
// Golden: golden/aircraft.ts (patched mirror of aircraft.ts + the models), test tests/aircraft_test.cpp.
#pragma once
#include "tune.hpp"
#include <cstdlib>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "projection.hpp"
#include "models.hpp"

namespace geo {
namespace aircraft {

// ============================================================ aircraft-models.ts
namespace am {
inline const double METAL = surfaceTag("metal"), GLASS = surfaceTag("glass");
inline const Rgb WHITE{0.93, 0.94, 0.96}, GREY{0.55, 0.57, 0.62}, DARK{0.1, 0.11, 0.13}, WINDOW{0.12, 0.16, 0.22};
}  // namespace am

// aircraft-models.ts:18 the navigation lights: red to port, green to starboard
inline void navLights(MeshBuilder& out, double span, double y, double z, double s) {
  box(out, -span, y, z, s, s, s, {1.0, 0.15, 0.12}, EMIT);
  box(out, span, y, z, s, s, s, {0.15, 1.0, 0.3}, EMIT);
}

// aircraft-models.ts:24 A narrow-body airliner, ~38 m long
inline void airliner(MeshBuilder& out) {
  using namespace am;
  tube(out, {{0, 0, 19.2}, {0, 0, 18.4}, {0, 0.1, 16.6}, {0, 0, 13}, {0, 0, -10}, {0, 0.4, -15}, {0, 1.1, -18.6}}, {0.05, 1.1, 1.85, 2.0, 2.0, 1.4, 0.25}, 10, WHITE, METAL);
  box(out, 0, 0.75, 16.9, 0.95, 0.32, 0.7, WINDOW, GLASS);
  box(out, 0, -1.05, 1, 1.7, 0.5, 13, {0.5, 0.5, 0.5}, BODY);
  for (double s : {-1.0, 1.0}) {
    for (int k = 0; k < 4; k++) {
      const double x = s * (3.2 + k * 3.4), z = 2.2 - k * 1.55, c = 3.0 - k * 0.45;
      box(out, x, -0.55 + k * 0.12, z, 1.75, 0.2, c, WHITE, METAL);
    }
    box(out, s * 16.8, 0.4, -3.6, 0.12, 0.9, 0.7, {0.5, 0.5, 0.5}, BODY);
    tube(out, {{s * 5.8, -1.45, 5.2}, {s * 5.8, -1.45, 1.6}}, {0.95, 0.85}, 8, GREY, METAL);
    box(out, s * 6.2, -0.3, -14.6, 3.0, 0.15, 1.2, WHITE, METAL);
  }
  box(out, 0, 3.6, -16.2, 0.18, 3.0, 1.9, {0.5, 0.5, 0.5}, BODY);
  navLights(out, 16.9, -0.1, -3.4, 0.22);
  box(out, 0, 6.5, -17.6, 0.2, 0.2, 0.2, {1, 1, 1}, EMIT);
}

// aircraft-models.ts:50 A light utility helicopter
inline void helicopter(MeshBuilder& out) {
  using namespace am;
  tube(out, {{0, 1.45, 2.4}, {0, 1.4, 2.05}, {0, 1.5, 1.0}, {0, 1.6, -0.6}, {0, 1.85, -1.6}, {0, 2.0, -2.2}}, {0.05, 0.7, 1.0, 1.05, 0.7, 0.35}, 9, {0.5, 0.5, 0.5}, BODY);
  box(out, 0, 1.6, 1.55, 0.82, 0.5, 0.55, WINDOW, GLASS);
  box(out, 0, 2.55, -0.3, 0.45, 0.3, 0.9, GREY, METAL);
  tube(out, {{0, 2.0, -2.0}, {0, 2.15, -6.6}}, {0.3, 0.14}, 6, {0.5, 0.5, 0.5}, BODY);
  box(out, 0, 2.75, -6.5, 0.07, 0.7, 0.4, {0.5, 0.5, 0.5}, BODY);
  box(out, 0, 2.15, -5.6, 1.0, 0.05, 0.25, DARK, FIXED);
  box(out, 0.2, 2.6, -6.75, 0.03, 0.55, 0.12, DARK, FIXED);
  for (double s : {-1.0, 1.0}) {
    box(out, s * 0.95, 0.05, 0.2, 0.06, 0.05, 1.6, DARK, FIXED);
    box(out, s * 0.75, 0.45, 0.9, 0.04, 0.42, 0.04, DARK, FIXED);
    box(out, s * 0.75, 0.45, -0.6, 0.04, 0.42, 0.04, DARK, FIXED);
  }
  box(out, 0, 2.85, 0, 0.12, 0.15, 0.12, DARK, FIXED);
  navLights(out, 1.05, 1.5, 0.2, 0.08);
  box(out, 0, 2.95, -6.9, 0.1, 0.1, 0.1, {1, 0.2, 0.15}, EMIT);
}

// aircraft-models.ts:78 Two crossed blades about the y axis at y = 0
inline void rotor(MeshBuilder& out, double r = 5.3) {
  box(out, 0, 0, 0, r, 0.03, 0.17, am::DARK, FIXED);
  box(out, 0, 0, 0, 0.17, 0.03, r, am::DARK, FIXED);
}

// aircraft-models.ts:93 the light plane's fuselage centre over its wheels
TUNE(double, LIGHT_PLANE_Y, 1.25);

// aircraft-models.ts:99
inline void highWingPlane(MeshBuilder& out, bool floats) {
  using namespace am;
  const double y = floats ? 2.3 : LIGHT_PLANE_Y;
  const double k = floats ? 1 : 0.78;
  std::vector<double> rr; for (double r : {0.55, 0.7, 0.8, 0.7, 0.18}) rr.push_back(r * k);
  tube(out, {{0, y, 4.0 * k}, {0, y, 3.3 * k}, {0, y + 0.15, 1.6 * k}, {0, y + 0.1, -1.5 * k}, {0, y + 0.4, -5.6 * k}}, rr, 8, {0.5, 0.5, 0.5}, BODY);
  box(out, 0, y + 0.55 * k, 2.0 * k, 0.66 * k, 0.25 * k, 0.5 * k, WINDOW, GLASS);
  for (double s : {-1.0, 1.0}) box(out, s * 0.72 * k, y + 0.35 * k, 0.6 * k, 0.02, 0.25 * k, 0.9 * k, WINDOW, GLASS);
  box(out, 0, y + 0.95 * k, 1.0 * k, 7.4 * k, 0.12, 0.95 * k, WHITE, METAL);
  box(out, 0, y + 0.6 * k, -5.2 * k, 2.4 * k, 0.08, 0.6 * k, WHITE, METAL);
  box(out, 0, y + 1.2 * k, -5.2 * k, 0.07, 0.85 * k, 0.55 * k, {0.5, 0.5, 0.5}, BODY);
  for (double s : {-1.0, 1.0}) {
    box(out, s * 1.9 * k, y + 0.35 * k, 1.0 * k, 1.2 * k, 0.04, 0.05, DARK, FIXED);
    if (floats) {
      tube(out, {{s * 1.35, 0.35, 4.3}, {s * 1.35, 0.4, 3.6}, {s * 1.35, 0.5, 0}, {s * 1.35, 0.55, -3.4}}, {0.08, 0.34, 0.4, 0.12}, 7, WHITE, METAL);
      box(out, s * 0.75, 1.2, 1.6, 0.6, 0.04, 0.04, DARK, FIXED);
      box(out, s * 0.75, 1.2, -1.0, 0.6, 0.04, 0.04, DARK, FIXED);
      box(out, s * 1.2, 1.2, 1.6, 0.04, 0.6, 0.04, DARK, FIXED);
      box(out, s * 1.2, 1.2, -1.0, 0.04, 0.6, 0.04, DARK, FIXED);
    } else {
      box(out, s * 0.75, 0.6, 0.2, 0.5, 0.04, 0.05, DARK, FIXED);
      box(out, s * 1.2, 0.27, 0.2, 0.07, 0.27, 0.13, DARK, FIXED);
    }
  }
  if (!floats) {
    box(out, 0, 0.55, 2.6, 0.04, 0.45, 0.04, DARK, FIXED);
    box(out, 0, 0.22, 2.6, 0.06, 0.22, 0.11, DARK, FIXED);
  }
  box(out, 0, y, 4.05 * k, 0.18, 0.18, 0.15, DARK, FIXED);
  navLights(out, 7.4 * k, y + 0.95 * k, 1.0 * k, 0.08);
}
inline void floatPlane(MeshBuilder& out) { highWingPlane(out, true); }   // aircraft-models.ts:95
inline void lightPlane(MeshBuilder& out) { highWingPlane(out, false); }  // aircraft-models.ts:99

// aircraft-models.ts:145 A rigid airship like LTA Research's Pathfinder 1
inline void airship(MeshBuilder& out) {
  using namespace am;
  const double L = 62, R = 10;
  const double zs[] = {1, 0.97, 0.88, 0.7, 0.4, 0, -0.4, -0.7, -0.88, -0.97, -1};
  auto prof = [&](double u) {
    const double t = (1 - u) / 2;
    const double q = (t - 0.38) / (t < 0.38 ? 0.38 : 0.62);
    return R * std::max(0.04, std::sqrt(std::max(0.0, 1 - q * q)));
  };
  std::vector<V3> path; std::vector<double> rad;
  for (double u : zs) { path.push_back({0, 0, u * L}); rad.push_back(prof(u)); }
  tube(out, path, rad, 16, {0.82, 0.84, 0.87}, METAL);
  tube(out, {{0, 0, 0.72 * L}, {0, 0, 0.6 * L}}, {prof(0.72) + 0.12, prof(0.6) + 0.12}, 16, {0.5, 0.5, 0.5}, BODY);
  const double fins[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& f : fins) {
    const double c = f[0], d = f[1];
    box(out, c * (R * 0.45 + 3.2), d * (R * 0.45 + 3.2), -0.8 * L, c != 0 ? 3.4 : 0.15, d != 0 ? 3.4 : 0.15, 6, {0.5, 0.5, 0.5}, BODY);
  }
  box(out, 0, -R - 1.2, 0.3 * L, 1.6, 1.3, 6.5, {0.75, 0.77, 0.8}, METAL);
  box(out, 0, -R - 1.3, 0.3 * L + 5.5, 1.5, 0.6, 1.2, WINDOW, GLASS);
  box(out, 0, -R - 2.6, 0.3 * L, 0.3, 0.3, 0.3, {1, 0.2, 0.15}, EMIT);
}

// aircraft-models.ts:171 A two-bladed propeller about the z axis at the origin
inline void propeller(MeshBuilder& out) { box(out, 0, 0, 0, 1.3, 0.1, 0.03, am::DARK, FIXED); }

// aircraft-models.ts:180 A hot-air balloon, ~18 m across, basket floor at y = 0
inline void hotAirBalloon(MeshBuilder& out, const Rgb& a = {0.95, 0.82, 0.18}, const Rgb& b = {0.96, 0.95, 0.92}) {
  using namespace am;
  const std::vector<std::pair<double, double>> prof = {{1.6, 6.5}, {3.6, 8.2}, {6.2, 10.6}, {8.3, 13.6}, {9.1, 16.2}, {8.9, 18.6}, {7.6, 21.0}, {5.2, 23.0}, {2.3, 24.2}, {0, 24.5}};
  const std::pair<Rgb, double> bands[] = {{a, FIXED}, {{0.5, 0.5, 0.5}, BODY}, {b, METAL}, {{0.5, 0.5, 0.5}, BODY}, {a, FIXED}, {{0.5, 0.5, 0.5}, BODY}, {b, METAL}, {{0.5, 0.5, 0.5}, BODY}, {a, FIXED}};
  for (size_t k = 0; k + 1 < prof.size(); k++) {
    const auto& bd = bands[k % 9];
    lathe(out, 0, 0, {prof[k], prof[k + 1]}, 14, bd.first, bd.second);
  }
  const double cs[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  for (const auto& c : cs) tube(out, {{c[0] * 0.62, 1.1, c[1] * 0.62}, {c[0] * 1.15, 6.5, c[1] * 1.15}}, {0.025}, 3, DARK, FIXED);
  box(out, 0, 0.55, 0, 0.65, 0.55, 0.65, {0.55, 0.38, 0.2}, FIXED);
  box(out, 0, 1.6, 0, 0.3, 0.2, 0.3, {1.0, 0.65, 0.25}, EMIT);
}

// aircraft-models.ts:203 A goose or duck in flight, facing +z, wings separate
inline void flyingBird(MeshBuilder& out) {
  using namespace am;
  tube(out, {{0, -0.02, 0.18}, {0, 0, 0.05}, {0, 0.01, -0.2}, {0, 0.03, -0.42}, {0, 0.05, -0.52}}, {0.08, 0.13, 0.13, 0.08, 0.02}, 7, {0.5, 0.5, 0.5}, BODY);
  tube(out, {{0, 0, 0.14}, {0, 0.03, 0.32}, {0, 0.05, 0.42}}, {0.06, 0.045, 0.045}, 6, DARK, FIXED);
  box(out, 0, 0.055, 0.46, 0.045, 0.045, 0.06, DARK, FIXED);
  box(out, 0, 0.045, 0.54, 0.02, 0.018, 0.04, {0.95, 0.55, 0.15}, FIXED);
  box(out, 0, -0.03, -0.5, 0.06, 0.012, 0.07, DARK, FIXED);
}

// aircraft-models.ts:214 One wing, root at the shoulder reaching to x = s * 0.8
inline void flyingWing(MeshBuilder& out, double s) {
  box(out, s * 0.2, 0, -0.02, 0.2, 0.018, 0.13, {0.5, 0.5, 0.5}, BODY);
  box(out, s * 0.52, 0, -0.06, 0.13, 0.014, 0.1, {0.5, 0.5, 0.5}, BODY);
  box(out, s * 0.74, 0, -0.09, 0.09, 0.012, 0.075, am::DARK, FIXED);
}

// ============================================================ aircraft.ts
using Col = std::array<double, 3>;

// ---- Babylon's matrix maths, as aircraft.ts uses it (a Matrix is a Float32Array of 16: row vectors, translation in [12..14]) ----
struct Q { double x, y, z, w; };
// math.vector Quaternion.RotationYawPitchRollToRef
inline Q quatYPR(double yaw, double pitch, double roll) {
  const double hr = roll * 0.5, hp = pitch * 0.5, hy = yaw * 0.5;
  const double sr = jsSin(hr), cr = jsCos(hr), sp = jsSin(hp), cp = jsCos(hp), sy = jsSin(hy), cy = jsCos(hy);
  return {cy * sp * cr + sy * cp * sr, sy * cp * cr - cy * sp * sr, cy * cp * sr - sy * sp * cr, cy * cp * cr + sy * sp * sr};
}
// math.vector Matrix.ComposeToRef(scale, rotation, translation)
inline void composeToRef(double sx, double sy, double sz, const Q& q, double tx, double ty, double tz, float* m) {
  const double x = q.x, y = q.y, z = q.z, w = q.w;
  const double x2 = x + x, y2 = y + y, z2 = z + z;
  const double xx = x * x2, xy = x * y2, xz = x * z2, yy = y * y2, yz = y * z2, zz = z * z2, wx = w * x2, wy = w * y2, wz = w * z2;
  m[0] = (float)((1 - (yy + zz)) * sx); m[1] = (float)((xy + wz) * sx); m[2] = (float)((xz - wy) * sx); m[3] = 0;
  m[4] = (float)((xy - wz) * sy); m[5] = (float)((1 - (xx + zz)) * sy); m[6] = (float)((yz + wx) * sy); m[7] = 0;
  m[8] = (float)((xz + wy) * sz); m[9] = (float)((yz - wx) * sz); m[10] = (float)((1 - (xx + yy)) * sz); m[11] = 0;
  m[12] = (float)tx; m[13] = (float)ty; m[14] = (float)tz; m[15] = 1;
}
inline void rotYToRef(double a, float* m) {   // Matrix.RotationYToRef
  const double s = jsSin(a), c = jsCos(a);
  const double v[16] = {c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, 0, 0, 0, 1};
  for (int i = 0; i < 16; i++) m[i] = (float)v[i];
}
inline void rotZToRef(double a, float* m) {   // Matrix.RotationZToRef
  const double s = jsSin(a), c = jsCos(a);
  const double v[16] = {c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  for (int i = 0; i < 16; i++) m[i] = (float)v[i];
}
inline void setTranslation(float* m, double x, double y, double z) { m[12] = (float)x; m[13] = (float)y; m[14] = (float)z; }
/** this.multiplyToRef(other, result): result = this * other (row vectors: this applied first); result may alias either */
inline void mulToRef(const float* a, const float* b, float* out) {
  float r[16];
  for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
    r[i * 4 + j] = (float)((double)a[i * 4] * b[j] + (double)a[i * 4 + 1] * b[4 + j] + (double)a[i * 4 + 2] * b[8 + j] + (double)a[i * 4 + 3] * b[12 + j]);
  for (int i = 0; i < 16; i++) out[i] = r[i];
}

// ---- drawing ----
TUNE(double, FAR_DRAW_R, 470);      // aircraft.ts:38 high craft further than this from the camera are drawn here instead, scaled down to match
TUNE(double, FAR_FOG, 0.00012);     // :40 fog on the far material
TUNE(double, NEAR_FOG, 0.0005);     // :42 fog on the helicopters and float planes

// ---- airliners ----
constexpr double JET_GAP[2] = {35, 80};
TUNE(int, JET_MAX, 3);
TUNE(double, JET_LATERAL, 2600); TUNE(double, JET_HALF, 9000);
constexpr double JET_SPEED[2] = {75, 105};
inline double JET_SCALE = 1.3;
// ---- helicopters ----
inline double HELI_GAP[2] = {2400, 4800}, HELI_FIRST[2] = {300, 2400};
TUNE(int, HELI_MAX, 2);
constexpr double HELI_ALT[2] = {120, 300}, HELI_SPEED[2] = {40, 60}, HELI_LATERAL[2] = {250, 1000};
TUNE(double, HELI_SIGHT, 1350); TUNE(double, HELI_CLOSE, 0.3);
TUNE(double, HELIPORT_NEAR, 2500); TUNE(double, HELIPORT_BOOST, 4); TUNE(double, HELIPORT_SHARE, 0.7); TUNE(double, HELIPORT_CLIMB, 0.3); TUNE(double, HELIPORT_SLOW, 350);
constexpr double HELI_FLYBY_MISS[2] = {60, 160};
TUNE(double, HELI_FLYBY_AHEAD, 0.95); TUNE(double, HELI_FLYBY_SIDE, 0.3);
constexpr double HELI_FLYBY_ALT[2] = {40, 110};
TUNE(double, HELI_FLYBY_ELEV, 0.36); TUNE(double, HELI_FLYBY_HEADON, 0.4); TUNE(double, HELI_FLYBY_LEG, 900); TUNE(double, HELI_FLYBY_SPEED, 45); TUNE(double, HELI_FLYBY_SCALE, 1.3); TUNE(double, HELI_ROOF_CLEAR, 20);
// ---- flocks and lone birds ----
constexpr double FLOCK_GAP[2] = {45, 110}, FLOCK_FIRST[2] = {15, 40}, FLOCK_MISS[2] = {15, 110}, FLOCK_ALT[2] = {35, 110};
TUNE(double, FLOCK_ELEV, 0.5); TUNE(double, FLOCK_HEADON, 0.3); TUNE(double, FLOCK_LEG, 650); TUNE(double, FLOCK_ROOF_CLEAR, 12);
TUNE(int, FLOCK_MAX, 3); TUNE(int, FLOCK_BIRDS, 16);
TUNE(double, FLOCK_SCALE, 1.25); TUNE(double, WING_FLAP, 0.65);
struct FlockKind { std::string name; int nLo, nHi; std::vector<Col> colour; double scale, speed, flap; bool vee; };
// ---- soaring birds ----
constexpr double SOAR_GAP[2] = {120, 300}, SOAR_FIRST[2] = {10, 40};
TUNE(int, SOAR_MAX, 2);
constexpr double SOAR_BIRDS[2] = {1, 4}, SOAR_ALT[2] = {50, 200}, SOAR_R[2] = {30, 75}, SOAR_DIST[2] = {120, 550}, SOAR_LIFE[2] = {100, 260};
TUNE(double, SOAR_LEAVE, 14); TUNE(double, SOAR_LEAVE_T, 70); TUNE(double, SOAR_SCALE, 2.1);
inline const std::vector<Col> SOAR_COLOUR = {{0.07, 0.07, 0.08}, {0.1, 0.09, 0.09}};
constexpr double ROTOR_SPIN = 28, ROTOR_Y = 2.95;
// ---- float planes ----
constexpr double SEA_CRUISE = 48, SEA_TAXI = 9, SEA_FLARE = 45, PROP_SPIN = 60, PROP_Z = 4.25, PROP_Y = 2.3;
// ---- light planes ----
inline double PROP_GAP[2] = {420, 900}, PROP_FIRST[2] = {60, 400};
TUNE(int, PROP_MAX, 2);
inline double PROP_SCALE = 1.6;
constexpr double PROP_SPEED[2] = {50, 65}, PROP_LATERAL[2] = {150, 1800}, PROP_HALF = 4000, LIGHT_PROP_Z = 4.25 * 0.78;
/** port-only (the glue asks for it, the goldens do not): a sky with more in it. The TS's jets are true to size, a few pixels long, and its helicopters 40 to 80 minutes apart. */
/** test aid GP_SKYBUSY=n: the first balloon and airship come sooner too */
inline double firstDiv() { static const char* e = std::getenv("GP_SKYBUSY"); static const double v = e ? std::max(1.0, std::atof(e)) : 1.0; return v; }
inline void livelySky() { JET_SCALE = 3; PROP_SCALE = 2.4; HELI_GAP[0] = 240; HELI_GAP[1] = 600; HELI_FIRST[0] = 40; HELI_FIRST[1] = 240; PROP_GAP[0] = 150; PROP_GAP[1] = 400; PROP_FIRST[0] = 20; PROP_FIRST[1] = 120; }
// ---- hot-air balloons ----
constexpr double BALLOON_GAP[2] = {3000, 6000}, BALLOON_FIRST[2] = {120, 2400};
TUNE(int, BALLOON_MAX, 4);
constexpr double BALLOON_GROUP[2] = {1, 3.6}, BALLOON_LAUNCH[2] = {450, 1100}, BALLOON_LAUNCH_ARC = 1.0, BALLOON_ALT[2] = {180, 480}, BALLOON_CLIMB = 1.6,
  BALLOON_FLIGHT[2] = {420, 900}, BALLOON_GONE = 4000, WIND[2] = {1.6, -0.9};
// ---- airship ----
constexpr double AIRSHIP_GAP[2] = {240, 900}, AIRSHIP_FIRST[2] = {5, 240}, AIRSHIP_LATERAL[2] = {2500, 6000}, AIRSHIP_HALF = 7000, AIRSHIP_ALT[2] = {300, 550}, AIRSHIP_SPEED[2] = {12, 18};

struct Region {
  std::vector<double> jetHeadings; double jetAlt[2];
  std::vector<Col> jetLiveries, heliLiveries;
  std::vector<std::array<double, 3>> seaRoute; int seaPlanes = 0; std::vector<Col> seaLiveries;
  std::vector<Col> balloonLiveries;
  double propAlt[2]; double propRate;
  std::vector<Col> propLiveries;
  std::vector<std::array<double, 2>> heliports;
  bool airship = false;
  std::vector<std::array<double, 3>> soarZones;
};

// aircraft.ts:196 REGIONS (any region but paris is San Francisco's)
inline const Region& regionOf(const std::string& id) {
  static const Region sf = [] {
    Region r;
    r.jetHeadings = {150, 150, 330, 290, 100, 270}; r.jetAlt[0] = 500; r.jetAlt[1] = 1400;
    r.jetLiveries = {{0.08, 0.2, 0.48}, {0.05, 0.12, 0.26}, {0.85, 0.32, 0.08}, {0.6, 0.08, 0.12}, {0.1, 0.45, 0.55}};
    r.heliLiveries = {{0.72, 0.1, 0.1}, {0.1, 0.2, 0.5}, {0.15, 0.15, 0.17}, {0.9, 0.55, 0.05}};
    r.seaRoute = {{37.8785, -122.5030, 0}, {37.8722, -122.4935, 0}, {37.8668, -122.4840, 70}, {37.8560, -122.4700, 260}, {37.8230, -122.4790, 300}, {37.8090, -122.4600, 280},
      {37.8095, -122.4130, 260}, {37.8000, -122.3850, 300}, {37.8210, -122.3950, 300}, {37.8300, -122.4230, 280}, {37.8480, -122.4520, 260}, {37.8610, -122.4800, 180},
      {37.8700, -122.4920, 50}, {37.8760, -122.5000, 0}, {37.8800, -122.5060, 0}};
    r.seaPlanes = 2; r.seaLiveries = {{0.78, 0.1, 0.08}, {0.95, 0.75, 0.1}, {0.1, 0.3, 0.6}};
    r.balloonLiveries = {{0.85, 0.12, 0.12}, {0.12, 0.32, 0.75}, {0.15, 0.6, 0.25}, {0.5, 0.15, 0.6}, {0.95, 0.45, 0.05}};
    r.propAlt[0] = 300; r.propAlt[1] = 650; r.propRate = 1;
    r.propLiveries = {{0.72, 0.1, 0.1}, {0.1, 0.25, 0.6}, {0.95, 0.7, 0.1}, {0.2, 0.45, 0.3}};
    r.airship = true;
    r.soarZones = {{37.835, -122.495, 3500}, {37.865, -122.51, 3500}, {37.9, -122.56, 5000}};
    return r;
  }();
  static const Region paris = [] {
    Region r;
    r.jetHeadings = {85, 85, 265, 265, 200, 20}; r.jetAlt[0] = 1500; r.jetAlt[1] = 2600;
    r.jetLiveries = {{0.06, 0.1, 0.34}, {1.0, 0.42, 0.04}, {0.06, 0.1, 0.34}, {0.55, 0.06, 0.14}, {0.1, 0.35, 0.6}};
    r.heliLiveries = {{0.1, 0.16, 0.42}, {0.82, 0.12, 0.08}, {0.95, 0.78, 0.08}, {0.15, 0.15, 0.17}};
    r.balloonLiveries = {{0.1, 0.22, 0.6}, {0.85, 0.1, 0.12}, {0.95, 0.8, 0.15}, {0.2, 0.55, 0.3}};
    r.propAlt[0] = 700; r.propAlt[1] = 1200; r.propRate = 0.6;
    r.propLiveries = {{0.1, 0.2, 0.55}, {0.75, 0.1, 0.1}, {0.15, 0.15, 0.17}};
    r.heliports = {{48.83315, 2.27322}};
    return r;
  }();
  return id == "paris" ? paris : sf;
}

// aircraft.ts:150 FLOCKS: kinds are picked evenly from these lists
inline const std::vector<FlockKind>& flocksOf(const std::string& id) {
  static const FlockKind MALLARDS{"mallard", 3, 7, {{0.45, 0.36, 0.27}, {0.5, 0.42, 0.32}, {0.3, 0.35, 0.3}}, 0.65, 20, 5, false};
  static const FlockKind CROWS{"crow", 1, 2, {{0.07, 0.07, 0.08}}, 0.55, 12, 3.5, false};
  static const std::vector<FlockKind> sf = {
    {"canada-goose", 7, 15, {{0.42, 0.34, 0.26}, {0.46, 0.38, 0.29}}, 1.1, 17, 2.8, true}, MALLARDS, CROWS,
    {"gull", 1, 3, {{0.78, 0.8, 0.83}, {0.7, 0.72, 0.76}}, 0.75, 11, 2.6, false}, {"gull", 1, 2, {{0.78, 0.8, 0.83}, {0.7, 0.72, 0.76}}, 0.75, 11, 2.6, false},
    {"pelican", 3, 8, {{0.42, 0.4, 0.38}, {0.48, 0.45, 0.42}}, 1.6, 13, 1.4, false}};
  static const std::vector<FlockKind> paris = {
    {"greylag", 6, 14, {{0.5, 0.47, 0.42}, {0.56, 0.51, 0.45}}, 1.1, 16, 2.8, true}, MALLARDS, CROWS,
    {"gull", 1, 3, {{0.8, 0.81, 0.83}}, 0.6, 11, 3, false},
    {"pigeon", 1, 5, {{0.45, 0.48, 0.55}, {0.52, 0.54, 0.6}}, 0.5, 17, 6, false}, {"pigeon", 1, 3, {{0.45, 0.48, 0.55}, {0.52, 0.54, 0.6}}, 0.5, 17, 6, false},
    {"swift", 4, 12, {{0.12, 0.11, 0.11}, {0.16, 0.14, 0.13}}, 0.45, 24, 7, false},
    {"heron", 1, 1, {{0.55, 0.57, 0.6}}, 1.4, 11, 1.6, false}};
  return id == "paris" ? paris : sf;
}

enum PoolName { P_JET, P_HELI, P_ROTOR, P_SEA, P_PROP, P_LIGHT, P_LPROP, P_SHIP, P_BALL, P_BIRD, P_WINGR, P_WINGL, P_COUNT };
inline const char* poolName(int p) {
  static const char* n[] = {"jet", "heli", "rotor", "sea", "prop", "light", "lprop", "ship", "ball", "bird", "wingR", "wingL"};
  return n[p];
}
/** the model of each pool (aircraft.ts Pool constructor's `build`) */
inline void buildPool(int p, MeshBuilder& mb) {
  switch (p) {
    case P_JET: airliner(mb); break; case P_HELI: helicopter(mb); break; case P_ROTOR: rotor(mb); break; case P_SEA: floatPlane(mb); break;
    case P_PROP: case P_LPROP: propeller(mb); break; case P_LIGHT: lightPlane(mb); break; case P_SHIP: airship(mb); break; case P_BALL: hotAirBalloon(mb); break;
    case P_BIRD: flyingBird(mb); break; case P_WINGR: flyingWing(mb, 1); break; case P_WINGL: flyingWing(mb, -1); break;
  }
}
/** drawn in the far (camera-relative, sky) material, or the near one: aircraft.ts passes `far` to jet, light, lprop, ship, ball */
inline bool poolIsFar(int p) { return p == P_JET || p == P_LIGHT || p == P_LPROP || p == P_SHIP || p == P_BALL; }

/** one instance: the matrix (Babylon layout, float) and the livery */
struct Inst { float m[16]; float c[3]; };
/** aircraft.ts Pool: the instances pushed this update; `shown` of them are on view after flush() */
struct Pool {
  bool exists = false; int max = 0, n = 0, shown = 0; std::vector<Inst> buf;
  void init(int mx) { exists = true; max = mx; buf.assign((size_t)mx, Inst{}); }
  void push(const float* m, const Col& c) {
    if (n >= max) return;
    for (int i = 0; i < 16; i++) buf[(size_t)n].m[i] = m[i];
    buf[(size_t)n].c[0] = (float)c[0]; buf[(size_t)n].c[1] = (float)c[1]; buf[(size_t)n].c[2] = (float)c[2];
    n++;
  }
  void flush() { shown = n; n = 0; }
};

/** the camera, in the world's frame: position and forward direction (an unset one is the TS's `new Vector3(at.x, 2, at.z)` and (0, 0, 1)) */
struct Cam { bool have = false; double x = 0, y = 2, z = 0, fx = 0, fy = 0, fz = 1; };

struct Jet { double x, z, y, h, speed, left; Col c; };
struct Pad { double x, z, g; };
struct Heli { double x, z, y, dx, dz, speed, left; Col c; double spin, scale; const Pad* pad; };
struct Prop { double x, z, y, h, speed, left; Col c; double spin; };
struct Sea { double s; Col c; double spin; };
struct Ball { double x, z, base, up, alt, flight, delay, bob, turn; Col c; };
struct FlockBird { double dx, dz, dy, ph; Col c; };
struct Flock { double x, z, y, h, left; const FlockKind* kind; std::vector<FlockBird> birds; };
struct SoarBird { double r, a, w, dy; Col c; };
struct Soar { double x, z, y, life, lh; std::vector<SoarBird> birds; };
struct RouteP { double x, z, a, s; };
struct Sample { std::string kind; double x, y, z; };
enum class SkyEvent { Heli, HeliClose, Heliport, Light, Balloon, Airship, Flock, Soar };

inline double mulberryNext(uint32_t& a) {   // aircraft.ts:790 mulberry
  a = a + 0x6d2b79f5u;
  uint32_t t = a;
  t = (uint32_t)imul((double)(t ^ (t >> 15)), (double)(t | 1));
  t ^= t + (uint32_t)imul((double)(t ^ (t >> 7)), (double)(t | 61));
  return (double)(t ^ (t >> 14)) / 4294967296.0;
}

class Aircraft {
 public:
  /** `seed`: the TS's aircraftSeed (any int below 2^31); `busy`: ?aircraft=N; `roofAt` empty = the TS's undefined (-Infinity).
   *  Mobile caps: `capJets` etc. below the TS's per-pool max (0 = the TS's own numbers). */
  Aircraft(const std::string& region, LatLon origin, std::function<double(double, double)> surfaceAt, double busy, uint32_t seed,
           std::function<double(double, double, double)> roofAt = nullptr, double capScale = 1.0)
      : surfaceAt_(std::move(surfaceAt)), roofAt_(std::move(roofAt)), reg_(&regionOf(region)), regionId_(region) {
    busy_ = std::max(0.1, busy);
    rs_ = (uint32_t)(20261127u ^ seed);
    const Region& reg = *reg_;
    auto n = [&](double k) { return std::max(1, (int)std::ceil(k * capScale * busy_)); };   // aircraft.ts:316 (capScale 1 = the TS's)
    const int nS = (int)jsRound(reg.seaPlanes * std::min(busy_, 3.0));
    const int nBird = FLOCK_MAX * FLOCK_BIRDS + (!reg.soarZones.empty() ? SOAR_MAX * (int)SOAR_BIRDS[1] : 0);
    pools_[P_JET].init(n(JET_MAX)); pools_[P_HELI].init(n(HELI_MAX)); pools_[P_ROTOR].init(n(HELI_MAX));
    if (nS && !reg.seaRoute.empty()) { pools_[P_SEA].init(nS); pools_[P_PROP].init(nS); }
    pools_[P_LIGHT].init(n(PROP_MAX)); pools_[P_LPROP].init(n(PROP_MAX));
    if (reg.airship) pools_[P_SHIP].init(1);
    pools_[P_BALL].init(n(BALLOON_MAX));
    pools_[P_BIRD].init(nBird); pools_[P_WINGR].init(nBird); pools_[P_WINGL].init(nBird);
    jetClock_ = 2 + r() * 6;
    heliClock_ = range(HELI_FIRST);
    propClock_ = range(PROP_FIRST);
    ballClock_ = range(BALLOON_FIRST) / firstDiv();
    shipClock_ = range(AIRSHIP_FIRST) / firstDiv();
    flockClock_ = range(FLOCK_FIRST);
    soarClock_ = range(SOAR_FIRST);
    kinds_ = &flocksOf(region);
    Projection proj(origin);
    for (const auto& ll : reg.heliports) { const Point q = proj.toLocal({ll[0], ll[1]}); pads_.push_back({q.x, q.z, surfaceAt_(q.x, q.z)}); }
    for (const auto& z : reg.soarZones) { const Point q = proj.toLocal({z[0], z[1]}); soarZones_.push_back({q.x, q.z, z[2]}); }
    if (!reg.seaRoute.empty() && nS) {
      double s = 0;
      for (size_t i = 0; i < reg.seaRoute.size(); i++) {
        const Point q = proj.toLocal({reg.seaRoute[i][0], reg.seaRoute[i][1]});
        if (i) { const RouteP& p = route_[i - 1]; s += jsHypot({q.x - p.x, q.z - p.z}); }
        route_.push_back({q.x, q.z, reg.seaRoute[i][2], s});
      }
      const RouteP &f = route_.front(), &l = route_.back();
      routeLen_ = s + jsHypot({f.x - l.x, f.z - l.z});
      for (int i = 0; i < nS; i++) { const double ss = ((double)i / nS) * routeLen_; sea_.push_back({ss, pick(reg.seaLiveries.empty() ? std::vector<Col>{{0.8, 0.1, 0.1}} : reg.seaLiveries), 0}); }
    }
  }

  const Pool& pool(int p) const { return pools_[p]; }
  double time() const { return t_; }
  int jets() const { return (int)jets_.size(); } int helis() const { return (int)helis_.size(); } int props() const { return (int)props_.size(); }
  int balls() const { return (int)balls_.size(); } int flocks() const { return (int)flocks_.size(); } int soars() const { return (int)soars_.size(); }
  bool shipUp() const { return hasShip_; } int seaPlanes() const { return (int)sea_.size(); }
  /** the pools' instance total shown last frame */
  int shown() const { int s = 0; for (const Pool& p : pools_) s += p.shown; return s; }
  /** a rider's-eye test aid: how far the busiest list is (nothing accumulates: every list is bounded by its pool's max, and every craft has a `left`) */
  size_t tracked() const { return jets_.size() + helis_.size() + props_.size() + balls_.size() + flocks_.size() + soars_.size() + (hasShip_ ? 1 : 0); }

  /** aircraft.ts:424 spawn: start one event now, near the rider */
  void spawn(SkyEvent kind, Point at, const Cam& cam) {
    const Region& reg = *reg_;
    if (kind == SkyEvent::Heli || kind == SkyEvent::HeliClose || kind == SkyEvent::Heliport) {
      if ((int)helis_.size() >= pools_[P_HELI].max) return;
      const Col bc = pick(reg.heliLiveries); const double bspin = r() * 6;
      const Pad* pad = (kind == SkyEvent::Heliport && !pads_.empty()) ? &pads_[0] : nullptr;
      if (pad) {
        const double a = r() * M_PI * 2; const bool out = r() < 0.5;
        const double L = HELI_SIGHT + jsHypot({pad->x - at.x, pad->z - at.z});
        const double ex = pad->x + jsSin(a) * L, ez = pad->z + jsCos(a) * L;
        const double sx = out ? pad->x : ex, sz = out ? pad->z : ez;
        const double dx = out ? jsSin(a) : -jsSin(a), dz = out ? jsCos(a) : -jsCos(a);
        const double y = pad->g + range(HELI_ALT); const double speed = range(HELI_SPEED);
        helis_.push_back({sx, sz, y, dx, dz, speed, L, bc, bspin, 1, pad});
      } else if (kind == SkyEvent::HeliClose) {
        const double miss = range(HELI_FLYBY_MISS);
        const Pass ps = planPass(at, miss, HELI_FLYBY_HEADON, cam);
        const double alt = ps.headOn ? range(HELI_FLYBY_ALT) : std::max(HELI_FLYBY_ALT[0], std::min(range(HELI_FLYBY_ALT), miss * HELI_FLYBY_ELEV));
        const double y = std::max(surfaceAt_(ps.px, ps.pz) + alt, roofFloor(ps.px, ps.pz, ps.dx, ps.dz, 400) + HELI_ROOF_CLEAR);
        helis_.push_back({ps.px - ps.dx * HELI_FLYBY_LEG, ps.pz - ps.dz * HELI_FLYBY_LEG, y, ps.dx, ps.dz, HELI_FLYBY_SPEED, 2 * HELI_FLYBY_LEG, bc, bspin, HELI_FLYBY_SCALE, nullptr});
      } else {
        const double off = range(HELI_LATERAL), half = std::sqrt(HELI_SIGHT * HELI_SIGHT - off * off);
        const Crossing k = crossing(at, off, half);
        const double y = surfaceAt_(at.x, at.z) + range(HELI_ALT); const double speed = range(HELI_SPEED);
        helis_.push_back({k.x, k.z, y, k.dx, k.dz, speed, 2 * half, bc, bspin, 1, nullptr});
      }
    } else if (kind == SkyEvent::Light) {
      if ((int)props_.size() >= pools_[P_LIGHT].max) return;
      const Crossing k = crossing(at, range(PROP_LATERAL), PROP_HALF);
      const double h = jsAtan2(k.dx, k.dz); const double y = range(reg.propAlt); const double speed = range(PROP_SPEED);
      const Col c = pick(reg.propLiveries);
      props_.push_back({k.x, k.z, y, h, speed, 2 * PROP_HALF, c, 0});
    } else if (kind == SkyEvent::Balloon) {
      const double fx = fwdX(cam), fz = fwdZ(cam);
      const double a = jsAtan2(fx, fz) + (r() * 2 - 1) * BALLOON_LAUNCH_ARC; const double d = range(BALLOON_LAUNCH);
      const double cx = at.x + jsSin(a) * d, cz = at.z + jsCos(a) * d;
      const int n = (int)std::floor(range(BALLOON_GROUP));
      for (int i = 0; i < n && (int)balls_.size() < pools_[P_BALL].max; i++) {
        const double x = cx + (r() - 0.5) * 160, z = cz + (r() - 0.5) * 160;
        const double base = surfaceAt_(x, z); const double alt = range(BALLOON_ALT); const double flight = range(BALLOON_FLIGHT);
        const double delay = i * (40 + r() * 80); const double bob = r() * 6; const double turn = r() * 6;
        const Col c = pick(reg.balloonLiveries);
        balls_.push_back({x, z, base, 0, alt, flight, delay, bob, turn, c});
      }
    } else if (kind == SkyEvent::Airship) {
      if (!pools_[P_SHIP].exists || hasShip_) return;
      const Crossing k = crossing(at, range(AIRSHIP_LATERAL), AIRSHIP_HALF);
      const double h = jsAtan2(k.dx, k.dz); const double y = range(AIRSHIP_ALT); const double speed = range(AIRSHIP_SPEED);
      ship_ = {k.x, k.z, y, h, speed, 2 * AIRSHIP_HALF, {0.15, 0.2, 0.32}}; hasShip_ = true;
    } else if (kind == SkyEvent::Flock) {
      if ((int)flocks_.size() < FLOCK_MAX) startFlock(at, cam);
    } else if (kind == SkyEvent::Soar) {
      if ((int)soars_.size() >= SOAR_MAX) return;
      const double fx = fwdX(cam), fz = fwdZ(cam);
      const double a = jsAtan2(fx, fz) + (r() * 2 - 1) * 1.2; const double d = range(SOAR_DIST);
      const double x = at.x + jsSin(a) * d, z = at.z + jsCos(a) * d;
      const double y = std::max(surfaceAt_(x, z) + range(SOAR_ALT), (roofAt_ ? roofAt_(x, z, 80) : -INFINITY) + 30);
      const int n = (int)std::floor(range(SOAR_BIRDS)); const double dir = r() < 0.5 ? -1 : 1;
      std::vector<SoarBird> birds;
      for (int i = 0; i < n; i++) {
        const double rr = range(SOAR_R); const double aa = r() * 6.3; const double w = dir * (9 + r() * 3) / rr; const double dy = (r() - 0.5) * 30;
        const Col c = pick(SOAR_COLOUR);
        birds.push_back({rr, aa, w, dy, c});
      }
      const double life = range(SOAR_LIFE); const double lh = r() * 6.3;
      soars_.push_back({x, z, y, life, lh, std::move(birds)});
    }
  }

  /** aircraft.ts:589 samples: where each craft is (for shots and probes) */
  std::vector<Sample> samples() {
    std::vector<Sample> out;
    for (const Jet& j : jets_) out.push_back({"jet", j.x, j.y, j.z});
    for (const Heli& h : helis_) out.push_back({"heli", h.x, h.y, h.z});
    for (const Prop& p : props_) out.push_back({"light", p.x, p.y, p.z});
    if (hasShip_) out.push_back({"airship", ship_.x, ship_.y, ship_.z});
    for (const Sea& s : sea_) { const Along p = along(s.s); out.push_back({"sea", p.x, p.a + waterAt(p.x, p.z), p.z}); }
    for (const Ball& b : balls_) if (b.delay <= 0) out.push_back({"balloon", b.x, b.base + b.up, b.z});
    for (const Flock& f : flocks_) out.push_back({f.kind->name, f.x, f.y, f.z});
    for (const Soar& f : soars_) out.push_back({"soar", f.x, f.y, f.z});
    return out;
  }

  /** aircraft.ts:604 update: `at` is the rider, the traffic is laid out round them; every pool's instances are in pool(p) afterwards */
  void update(double dt, Point at, const Cam& cam) {
    dt = std::min(dt, 0.25);
    t_ += dt;
    const double cx = cam.have ? cam.x : at.x, cy = cam.have ? cam.y : 2, cz = cam.have ? cam.z : at.z;
    const double cp[3] = {cx, cy, cz};
    lastAt_ = at; lastCam_ = cam;
    Pool* P = pools_;

    // airliners: straight passes, a new one every JET_GAP seconds (two already on their way at the start)
    if (t_ == dt) for (int i = 0; i < std::min(2, P[P_JET].max); i++) spawnJet(at, 0.2 + r() * 0.6);
    jetClock_ -= dt;
    if (jetClock_ <= 0) {
      jetClock_ = range(JET_GAP) / busy_;
      if ((int)jets_.size() < P[P_JET].max) spawnJet(at, 0);
    }
    jets_.erase(std::remove_if(jets_.begin(), jets_.end(), [](const Jet& j) { return !(j.left > 0); }), jets_.end());
    for (Jet& j : jets_) {
      const double d = j.speed * dt;
      j.x += jsSin(j.h) * d; j.z += jsCos(j.h) * d; j.left -= d;
      farCompose(j.x, j.y, j.z, JET_SCALE, quatYPR(j.h, 0, 0), cp);
      P[P_JET].push(m_, j.c);
    }
    P[P_JET].flush();

    // helicopters: one now and then, crossing; near a heliport the clock runs faster and most use the pad
    const Pad* pad = nearPad(at);
    heliClock_ -= dt * (pad ? HELIPORT_BOOST : 1);
    if (heliClock_ <= 0) {
      heliClock_ = range(HELI_GAP) / busy_;
      SkyEvent ev;
      if (pad && r() < HELIPORT_SHARE) ev = SkyEvent::Heliport;
      else ev = r() < HELI_CLOSE ? SkyEvent::HeliClose : SkyEvent::Heli;
      spawn(ev, at, cam);
    }
    helis_.erase(std::remove_if(helis_.begin(), helis_.end(), [](const Heli& h) { return !(h.left > 0); }), helis_.end());
    for (Heli& h : helis_) {
      const double dp = h.pad ? jsHypot({h.x - h.pad->x, h.z - h.pad->z}) : INFINITY;
      const double v = h.speed * std::min(1.0, 0.15 + dp / HELIPORT_SLOW);
      h.x += h.dx * v * dt; h.z += h.dz * v * dt; h.left -= v * dt;
      const double ground = surfaceAt_(h.x, h.z);
      double y = std::max(h.y, ground + 60);
      if (h.pad) y = std::max(ground + 1, std::min(y, h.pad->g + 1 + dp * HELIPORT_CLIMB));
      y += jsSin(t_ * 0.9 + h.spin) * 0.4;
      const double pitch = 0.12 * v / h.speed, k = h.scale;
      composeToRef(k, k, k, quatYPR(jsAtan2(h.dx, h.dz), pitch, 0), h.x, y, h.z, m_);
      P[P_HELI].push(m_, h.c);
      h.spin += ROTOR_SPIN * dt;
      rotYToRef(h.spin, m2_);
      setTranslation(m2_, 0, ROTOR_Y, 0);
      mulToRef(m2_, m_, m2_);
      P[P_ROTOR].push(m2_, h.c);
    }
    P[P_HELI].flush(); P[P_ROTOR].flush();

    // flocks and lone birds: a pass every FLOCK_GAP seconds, wings flapping
    flockClock_ -= dt;
    if (flockClock_ <= 0) {
      flockClock_ = range(FLOCK_GAP) / busy_;
      spawn(SkyEvent::Flock, at, cam);
    }
    // soaring birds over their zones: a thermal now and then, circled a while, then left for the next
    if (!soarZones_.empty()) {
      soarClock_ -= dt;
      if (soarClock_ <= 0) {
        soarClock_ = range(SOAR_GAP) / busy_;
        if (inSoarZone(at)) spawn(SkyEvent::Soar, at, cam);
      }
    }
    soars_.erase(std::remove_if(soars_.begin(), soars_.end(), [](const Soar& f) { return !(f.life > -SOAR_LEAVE_T); }), soars_.end());
    flocks_.erase(std::remove_if(flocks_.begin(), flocks_.end(), [](const Flock& f) { return !(f.left > 0); }), flocks_.end());
    for (Flock& f : flocks_) {
      const double d = f.kind->speed * dt;
      f.x += jsSin(f.h) * d; f.z += jsCos(f.h) * d; f.left -= d;
      const double ch = jsCos(f.h), sh = jsSin(f.h), sz = f.kind->scale * FLOCK_SCALE;
      const Q q = quatYPR(f.h, 0, 0);
      for (const FlockBird& b : f.birds) {
        const double flap = jsSin(t_ * f.kind->flap * M_PI * 2 + b.ph);
        const double x = f.x + b.dx * ch + b.dz * sh, z = f.z - b.dx * sh + b.dz * ch;
        composeToRef(sz, sz, sz, q, x, f.y + b.dy - flap * 0.04 * sz, z, m_);
        P[P_BIRD].push(m_, b.c);
        for (int w = 0; w < 2; w++) {
          const double s = w == 0 ? 1 : -1;
          rotZToRef(s * WING_FLAP * flap, m2_);
          setTranslation(m2_, s * 0.08, 0.03, 0);
          mulToRef(m2_, m_, m2_);
          P[w == 0 ? P_WINGR : P_WINGL].push(m2_, b.c);
        }
      }
    }
    for (Soar& f : soars_) {
      f.life -= dt;
      if (f.life < 0) { f.x += jsSin(f.lh) * SOAR_LEAVE * dt; f.z += jsCos(f.lh) * SOAR_LEAVE * dt; }
      const double sz = SOAR_SCALE * FLOCK_SCALE;
      for (SoarBird& b : f.birds) {
        b.a += b.w * dt;
        const double x = f.x + jsSin(b.a) * b.r, z = f.z + jsCos(b.a) * b.r;
        const double sg = b.w > 0 ? 1 : b.w < 0 ? -1 : 0;
        const double h = b.a + sg * M_PI / 2;
        const double glide = std::pow(std::max(0.0, jsSin(t_ * 0.37 + b.r)), 8);
        const double flap = jsSin(t_ * 1.6 * M_PI * 2 + b.r) * glide;
        composeToRef(sz, sz, sz, quatYPR(h, 0, -sg * 0.35), x, f.y + b.dy, z, m_);
        P[P_BIRD].push(m_, b.c);
        for (int w = 0; w < 2; w++) {
          const double s = w == 0 ? 1 : -1;
          rotZToRef(s * (0.12 + WING_FLAP * flap), m2_);
          setTranslation(m2_, s * 0.08, 0.03, 0);
          mulToRef(m2_, m_, m2_);
          P[w == 0 ? P_WINGR : P_WINGL].push(m2_, b.c);
        }
      }
    }
    P[P_BIRD].flush(); P[P_WINGR].flush(); P[P_WINGL].flush();

    // float planes: round their loop, slowing to a taxi on the water
    if (P[P_SEA].exists && P[P_PROP].exists) {
      for (Sea& s : sea_) {
        const Along p = along(s.s);
        const double v = SEA_TAXI + (SEA_CRUISE - SEA_TAXI) * std::min(1.0, p.a / SEA_FLARE);
        s.s += v * dt;
        const double y = waterAt(p.x, p.z) + p.a;
        const double pitch = -jsAtan(p.climb) - (p.a > 0 && p.a < SEA_FLARE ? 0.06 : 0);
        composeToRef(1, 1, 1, quatYPR(p.h, pitch, 0), p.x, y, p.z, m_);
        P[P_SEA].push(m_, s.c);
        s.spin += PROP_SPIN * dt;
        rotZToRef(s.spin, m2_);
        setTranslation(m2_, 0, PROP_Y, PROP_Z);
        mulToRef(m2_, m_, m2_);
        P[P_PROP].push(m2_, s.c);
      }
      P[P_SEA].flush(); P[P_PROP].flush();
    }

    // light planes: straight high passes now and then
    propClock_ -= dt * reg_->propRate;
    if (propClock_ <= 0) {
      propClock_ = range(PROP_GAP) / busy_;
      spawn(SkyEvent::Light, at, cam);
    }
    props_.erase(std::remove_if(props_.begin(), props_.end(), [](const Prop& p) { return !(p.left > 0); }), props_.end());
    for (Prop& p : props_) {
      const double d = p.speed * dt;
      p.x += jsSin(p.h) * d; p.z += jsCos(p.h) * d; p.left -= d;
      farCompose(p.x, p.y, p.z, PROP_SCALE, quatYPR(p.h, 0, 0), cp);
      P[P_LIGHT].push(m_, p.c);
      p.spin += PROP_SPIN * dt;
      rotZToRef(p.spin, m2_);
      setTranslation(m2_, 0, LIGHT_PLANE_Y, LIGHT_PROP_Z + 0.2);
      mulToRef(m2_, m_, m2_);
      P[P_LPROP].push(m2_, p.c);
    }
    P[P_LIGHT].flush(); P[P_LPROP].flush();

    // the airship: a slow pass far off; the next comes a while after it is gone
    if (P[P_SHIP].exists) {
      if (!hasShip_) {
        shipClock_ -= dt;
        if (shipClock_ <= 0) { shipClock_ = range(AIRSHIP_GAP) / busy_; spawn(SkyEvent::Airship, at, cam); }
      }
      if (hasShip_) {
        Jet& a = ship_;
        const double d = a.speed * dt;
        a.x += jsSin(a.h) * d; a.z += jsCos(a.h) * d; a.left -= d;
        farCompose(a.x, a.y, a.z, 1, quatYPR(a.h, 0, 0), cp);
        P[P_SHIP].push(m_, a.c);
        if (a.left <= 0) hasShip_ = false;
      }
      P[P_SHIP].flush();
    }

    // hot-air balloons: a launch now and then; up, downwind a while, down again, gone
    ballClock_ -= dt;
    if (ballClock_ <= 0) {
      ballClock_ = range(BALLOON_GAP) / busy_;
      spawn(SkyEvent::Balloon, at, cam);
    }
    balls_.erase(std::remove_if(balls_.begin(), balls_.end(), [&](const Ball& b) { return (b.flight <= 0 && b.up <= 0) || !(jsHypot({b.x - at.x, b.z - at.z}) < BALLOON_GONE); }), balls_.end());
    for (Ball& b : balls_) {
      if (b.delay > 0) { b.delay -= dt; continue; }
      b.flight -= dt;
      if (b.flight > 0) b.up = std::min(b.alt, b.up + BALLOON_CLIMB * dt);
      else b.up -= BALLOON_CLIMB * 0.7 * dt;
      const double drift = std::min(1.0, b.up / 40);
      b.x += WIND[0] * dt * drift; b.z += WIND[1] * dt * drift; b.turn += dt * 0.05;
      const double y = b.base + std::max(0.0, b.up) + (b.up > 30 ? jsSin(t_ * 0.12 + b.bob) * 6 : 0);
      farCompose(b.x, y, b.z, 1, quatYPR(b.turn, 0, 0), cp);
      P[P_BALL].push(m_, b.c);
    }
    P[P_BALL].flush();
  }

 private:
  struct Pass { double px, pz, dx, dz; bool headOn; };
  struct Crossing { double x, z, dx, dz; };
  struct Along { double x, z, a, h, climb; };
  std::function<double(double, double)> surfaceAt_;
  std::function<double(double, double, double)> roofAt_;
  const Region* reg_; std::string regionId_;
  double busy_ = 1; uint32_t rs_ = 0;
  Pool pools_[P_COUNT];
  std::vector<Jet> jets_; std::vector<Heli> helis_; std::vector<Prop> props_; std::vector<Ball> balls_; std::vector<Flock> flocks_; std::vector<Soar> soars_;
  Jet ship_{}; bool hasShip_ = false;
  std::vector<Sea> sea_; std::vector<RouteP> route_; double routeLen_ = 0;
  std::vector<Pad> pads_; std::vector<std::array<double, 3>> soarZones_;
  const std::vector<FlockKind>* kinds_ = nullptr;
  double jetClock_ = 0, heliClock_ = 0, propClock_ = 0, ballClock_ = 0, shipClock_ = 0, flockClock_ = 0, soarClock_ = 0, t_ = 0;
  Point lastAt_{}; Cam lastCam_{};
  float m_[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}, m2_[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

  double r() { return mulberryNext(rs_); }
  double range(const double (&a)[2]) { const double lo = a[0], hi = a[1]; return lo + r() * (hi - lo); }
  template <class T> const T& pick(const std::vector<T>& xs) { const double u = r(); return xs[(size_t)std::floor(u * (double)xs.size()) % xs.size()]; }
  static double fwdX(const Cam& c) { const double f[2] = {c.have ? c.fx : 0, c.have ? c.fz : 1}; const double l = jsOr1(jsHypot({f[0], f[1]})); return f[0] / l; }
  static double fwdZ(const Cam& c) { const double f[2] = {c.have ? c.fx : 0, c.have ? c.fz : 1}; const double l = jsOr1(jsHypot({f[0], f[1]})); return f[1] / l; }

  // aircraft.ts:378 a flight on one of the region's headings, its track passing the rider; `along` 0 starts it at the far end
  void spawnJet(Point at, double alongV) {
    const double h = pick(reg_->jetHeadings) * M_PI / 180;
    const double dx = jsSin(h), dz = jsCos(h);
    const double off = (r() * 2 - 1) * JET_LATERAL;
    const double back = JET_HALF * (1 - 2 * alongV);
    const double y = range(reg_->jetAlt); const double speed = range(JET_SPEED);
    const Col c = pick(reg_->jetLiveries);
    jets_.push_back({at.x - dx * back + dz * off, at.z - dz * back - dx * off, y, h, speed, 2 * JET_HALF * (1 - alongV), c});
  }
  // aircraft.ts:396 a straight track at `off` m to one side of the rider on a random bearing, its ends `half` m either way
  Crossing crossing(Point at, double off, double half) {
    const double a = r() * M_PI * 2, dx = jsSin(a), dz = jsCos(a);
    const double side = r() < 0.5 ? -1 : 1;
    return {at.x + dz * off * side - dx * half, at.z - dx * off * side - dz * half, dx, dz};
  }
  const Pad* nearPad(Point at) const { for (const Pad& p : pads_) if (jsHypot({p.x - at.x, p.z - at.z}) < HELIPORT_NEAR) return &p; return nullptr; }
  bool inSoarZone(Point at) const { for (const auto& z : soarZones_) if (jsHypot({z[0] - at.x, z[1] - at.z}) < z[2]) return true; return false; }

  // aircraft.ts:500 a straight pass near the rider, in the camera's view
  Pass planPass(Point at, double miss, double headOnShare, const Cam& cam) {
    double fx = cam.have ? cam.fx : 0, fz = cam.have ? cam.fz : 1;
    const double fl = jsOr1(jsHypot({fx, fz})); fx /= fl; fz /= fl;
    const double side = r() < 0.5 ? -1 : 1;
    const double skew = (r() - 0.5) * 0.8;
    double dx, dz;
    const bool headOn = r() < headOnShare;
    const double sd = side * miss * (headOn ? HELI_FLYBY_SIDE * 0.25 : HELI_FLYBY_SIDE);
    const double px = at.x + fx * miss * HELI_FLYBY_AHEAD + fz * sd;
    const double pz = at.z + fz * miss * HELI_FLYBY_AHEAD - fx * sd;
    if (headOn) { dx = -fx * jsCos(skew * 0.05) + fz * jsSin(skew * 0.05); dz = -fz * jsCos(skew * 0.05) - fx * jsSin(skew * 0.05); }
    else {
      dx = fz * jsCos(skew) + fx * jsSin(skew); dz = -fx * jsCos(skew) + fz * jsSin(skew);
      if (r() < 0.5) { dx = -dx; dz = -dz; }
    }
    return {px, pz, dx, dz, headOn};
  }
  // aircraft.ts:530 the highest roof top within reach of a track through (px, pz) along (dx, dz); -Infinity if none known
  double roofFloor(double px, double pz, double dx, double dz, double leg) const {
    if (!roofAt_) return -INFINITY;
    double top = -INFINITY;
    for (int k = -4; k <= 4; k++) top = std::max(top, roofAt_(px + dx * k * leg / 4, pz + dz * k * leg / 4, 50));
    return top;
  }
  // aircraft.ts:539 a flock of geese or ducks on a pass near the rider
  void startFlock(Point at, const Cam& cam) {
    const FlockKind& kind = pick(*kinds_);
    const double miss = range(FLOCK_MISS);
    const Pass ps = planPass(at, miss, FLOCK_HEADON, cam);
    const double alt = ps.headOn ? range(FLOCK_ALT) : std::max(FLOCK_ALT[0], std::min(range(FLOCK_ALT), miss * FLOCK_ELEV));
    const double y = std::max(surfaceAt_(ps.px, ps.pz) + alt, roofFloor(ps.px, ps.pz, ps.dx, ps.dz, 300) + FLOCK_ROOF_CLEAR);
    const double nr = kind.nLo + r() * (kind.nHi - kind.nLo);
    const int n = std::min(FLOCK_BIRDS, (int)jsRound(nr));
    const double sz = kind.scale * FLOCK_SCALE;
    std::vector<FlockBird> birds;
    for (int i = 0; i < n; i++) {
      const double rank = std::ceil(i / 2.0), side = i % 2 ? 1 : -1;
      auto j = [&]() { return (r() - 0.5) * 0.5 * sz; };
      if (kind.vee) {
        const double dx = side * rank * 1.5 * sz + j(), dz = -rank * 1.3 * sz + j(), dy = j() * 0.6, ph = r() * 6.3; const Col c = pick(kind.colour);
        birds.push_back({dx, dz, dy, ph, c});
      } else {
        const double dx = (r() - 0.5) * 4 * sz, dz = -i * 1.4 * sz + j(), dy = j(), ph = r() * 6.3; const Col c = pick(kind.colour);
        birds.push_back({dx, dz, dy, ph, c});
      }
    }
    flocks_.push_back({ps.px - ps.dx * FLOCK_LEG, ps.pz - ps.dz * FLOCK_LEG, y, jsAtan2(ps.dx, ps.dz), 2 * FLOCK_LEG, &kind, std::move(birds)});
  }
  // aircraft.ts:563 place a high craft camera-relatively: world position -> the matrix's translation and scale
  void farCompose(double x, double y, double z, double s, const Q& q, const double* cam) {
    const double vx = x - cam[0], vy = y - cam[1], vz = z - cam[2];
    const double d = jsHypot({vx, vy, vz});
    const double k = d > FAR_DRAW_R ? FAR_DRAW_R / d : 1;
    composeToRef(s * k, s * k, s * k, q, cam[0] + vx * k, cam[1] + vy * k, cam[2] + vz * k, m_);
  }
  // aircraft.ts:571 a position along the float planes' loop
  Along along(double s) const {
    const std::vector<RouteP>& R = route_; const double L = routeLen_;
    s = std::fmod(std::fmod(s, L) + L, L);
    size_t i = 0;
    while (i < R.size() - 1 && R[i + 1].s <= s) i++;
    const RouteP& p = R[i]; const RouteP& q = R[(i + 1) % R.size()];
    const double seg = (i + 1 < R.size() ? q.s : L) - p.s;
    const double u = seg > 0 ? (s - p.s) / seg : 0;
    return {p.x + (q.x - p.x) * u, p.z + (q.z - p.z) * u, p.a + (q.a - p.a) * u, jsAtan2(q.x - p.x, q.z - p.z), seg > 0 ? (q.a - p.a) / seg : 0};
  }
  double waterAt(double x, double z) const { return std::max(0.0, surfaceAt_(x, z)); }
};

}  // namespace aircraft
}  // namespace geo
