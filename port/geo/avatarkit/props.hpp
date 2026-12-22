// avatarkit/props.hpp — the crowd's small rigid props built from Babylon primitives: render/skateboard.ts (buildSkateboard) and render/wheelchair.ts (buildWheelchair). Same names and numbers as the TS;
// each is two Mesh.MergeMeshes of primitives that carry their own position/rotation (bike.hpp's mergeMeshes does the world-matrix bake). render/pram.ts at the end: the chassis
// as in the TS, the bassinet and the hood built here from the same curves (their triangles are not Babylon's: ExtrudeShapeCustom and a sliced DOUBLESIDE sphere are not ported).
#pragma once
#include "bike.hpp"

namespace geo {
namespace avatarkit {
namespace bmesh {

// skateboard.ts:11 BOARD
constexpr double BOARD_LEN = 0.62, BOARD_WID = 0.21, BOARD_THICK = 0.014, BOARD_TAIL = 0.14, BOARD_KICK = 0.3;
constexpr double BOARD_WHEEL_R = 0.028, BOARD_WHEEL_W = 0.035, BOARD_TRUCK_W = 0.17, BOARD_TRUCK_H = 0.045, BOARD_BASE = 0.4;
constexpr double BOARD_TOP = BOARD_WHEEL_R * 2 + BOARD_TRUCK_H * 0.6 + BOARD_THICK;  // :20

struct SkateboardMeshes { MeshData deck, gear; };

// skateboard.ts:23: along x, y up, the ground at y = 0
inline SkateboardMeshes buildSkateboard() {
  Tree t;
  int world = t.add("world", false);  // the meshes have no parent; this only owns nothing
  (void)world;
  const double deckY = BOARD_TOP - BOARD_THICK / 2;
  std::vector<int> deck, gear;
  auto mesh = [&](MeshData d) { int m = t.add("m", true); t.nodes[m].data = std::move(d); return m; };
  int mid = mesh(createBox(BOARD_LEN, BOARD_THICK, BOARD_WID));
  t.nodes[mid].position.y = deckY;
  deck.push_back(mid);
  for (int s : {-1, 1}) {
    int tail = mesh(createBox(BOARD_TAIL, BOARD_THICK, BOARD_WID * 0.92));
    t.nodes[tail].rotation.z = s * BOARD_KICK;
    t.nodes[tail].position.set(s * (BOARD_LEN / 2 + jsCos(BOARD_KICK) * BOARD_TAIL / 2 - 0.004), deckY + jsSin(BOARD_KICK) * BOARD_TAIL / 2, 0);
    deck.push_back(tail);
    double ax = s * BOARD_BASE / 2;
    int hanger = mesh(createBox(0.04, BOARD_TRUCK_H, BOARD_TRUCK_W));
    t.nodes[hanger].position.set(ax, BOARD_WHEEL_R * 2 + BOARD_TRUCK_H / 2 - 0.01, 0);
    gear.push_back(hanger);
    for (int k : {-1, 1}) {
      int w = mesh(createCylinder(BOARD_WHEEL_R * 2, BOARD_WHEEL_W, 10));
      t.nodes[w].rotation.x = PI / 2;
      t.nodes[w].position.set(ax, BOARD_WHEEL_R, k * (BOARD_TRUCK_W / 2 + BOARD_WHEEL_W / 2));
      gear.push_back(w);
    }
  }
  SkateboardMeshes o;
  o.deck = mergeMeshes(t, deck);
  o.gear = mergeMeshes(t, gear);
  return o;
}

// wheelchair.ts:12 CHAIR
constexpr double CH_SEAT_Y = 0.5, CH_SEAT_W = 0.42, CH_SEAT_D = 0.42, CH_SEAT_T = 0.05, CH_BACK_H = 0.42, CH_BACK_LEAN = 0.12;
constexpr double CH_WHEEL_R = 0.3, CH_TYRE = 0.022, CH_WHEEL_X = 0.29, CH_WHEEL_BACK = 0.06, CH_RIM_INSET = 0.03;
constexpr double CH_CASTER_R = 0.075, CH_CASTER_FWD = 0.42, CH_CASTER_X = 0.2, CH_TUBE = 0.012;
constexpr double CH_FOOT_Y = 0.09, CH_FOOT_FWD = 0.42, CH_FOOT_W = 0.3, CH_FOOT_D = 0.14, CH_HANDLE_H = 0.9;

struct WheelchairMeshes { MeshData frame, dark; };

// wheelchair.ts:30 buildWheelchair(scene, name, cx, cz, feetZ?)
inline WheelchairMeshes buildWheelchair(double cx, double cz, bool hasFeetZ, double feetZ) {
  Tree t;
  std::vector<int> frame, dark;
  auto mesh = [&](MeshData d) { int m = t.add("m", true); t.nodes[m].data = std::move(d); return m; };
  auto tube = [&](const Vector3& a, const Vector3& b, double r = CH_TUBE) { frame.push_back(mesh(createTube({a, b}, r, 6, true))); };
  const double sy = CH_SEAT_Y - CH_SEAT_T;
  const double front = cz + CH_SEAT_D / 2;
  const double back = cz - CH_SEAT_D / 2;
  const double fz = hasFeetZ ? std::max(front + 0.08, feetZ) : cz + CH_FOOT_FWD;
  int seat = mesh(createBox(CH_SEAT_W, CH_SEAT_T, CH_SEAT_D));
  t.nodes[seat].position.set(cx, sy + CH_SEAT_T / 2, cz);
  dark.push_back(seat);
  int backrest = mesh(createBox(CH_SEAT_W, CH_BACK_H, 0.03));
  t.nodes[backrest].position.set(cx, CH_SEAT_Y + CH_BACK_H / 2, back - CH_BACK_LEAN / 2);
  t.nodes[backrest].rotation.x = -jsAtan2(CH_BACK_LEAN, CH_BACK_H);
  dark.push_back(backrest);
  for (int s : {-1, 1}) {
    double x = cx + s * (CH_SEAT_W / 2 + 0.01);
    Vector3 postTop(x, CH_HANDLE_H, back - CH_BACK_LEAN - 0.02);
    tube(Vector3(x, sy, back), Vector3(x, sy, front));
    tube(Vector3(x, sy, back), postTop);
    tube(postTop, Vector3(x, CH_HANDLE_H, back - CH_BACK_LEAN - 0.12), 0.016);
    tube(Vector3(x, sy, front), Vector3(cx + s * CH_CASTER_X, CH_CASTER_R * 2 + 0.05, cz + CH_CASTER_FWD));
    tube(Vector3(x, sy, front), Vector3(cx + s * CH_FOOT_W / 2, CH_FOOT_Y, fz));
    double cxw = cx + s * CH_CASTER_X;
    tube(Vector3(cxw, CH_CASTER_R * 2 + 0.05, cz + CH_CASTER_FWD), Vector3(cxw, CH_CASTER_R, cz + CH_CASTER_FWD - 0.03));
    int caster = mesh(createCylinder(CH_CASTER_R * 2, 0.025, 12));
    t.nodes[caster].rotation.z = PI / 2;
    t.nodes[caster].position.set(cxw, CH_CASTER_R, cz + CH_CASTER_FWD - 0.03);
    dark.push_back(caster);
    double wx = cx + s * CH_WHEEL_X;
    double az = cz - CH_WHEEL_BACK;
    int tyre = mesh(createTorus((CH_WHEEL_R - CH_TYRE) * 2, CH_TYRE * 2, 28));
    t.nodes[tyre].rotation.z = PI / 2;
    t.nodes[tyre].position.set(wx, CH_WHEEL_R, az);
    dark.push_back(tyre);
    int rim = mesh(createTorus((CH_WHEEL_R - CH_TYRE * 2.2) * 2, 0.012, 28));
    t.nodes[rim].rotation.z = PI / 2;
    t.nodes[rim].position.set(wx, CH_WHEEL_R, az);
    frame.push_back(rim);
    int push = mesh(createTorus((CH_WHEEL_R - 0.04) * 2, 0.014, 24));
    t.nodes[push].rotation.z = PI / 2;
    t.nodes[push].position.set(wx + s * CH_RIM_INSET, CH_WHEEL_R, az);
    frame.push_back(push);
    for (int k = 0; k < 6; k++) {
      double a = ((double)k / 6) * PI;
      double dz = jsCos(a) * (CH_WHEEL_R - CH_TYRE * 2), dy = jsSin(a) * (CH_WHEEL_R - CH_TYRE * 2);
      tube(Vector3(wx, CH_WHEEL_R - dy, az - dz), Vector3(wx, CH_WHEEL_R + dy, az + dz), 0.004);
    }
    tube(Vector3(wx, CH_WHEEL_R, az), Vector3(x, CH_WHEEL_R, az), 0.014);
    tube(Vector3(x, CH_WHEEL_R, az), Vector3(x, sy, az), 0.014);
  }
  tube(Vector3(cx - CH_SEAT_W / 2, sy, cz), Vector3(cx + CH_SEAT_W / 2, sy, cz));
  int foot = mesh(createBox(CH_FOOT_W, 0.015, CH_FOOT_D));
  t.nodes[foot].position.set(cx, CH_FOOT_Y, fz);
  frame.push_back(foot);
  WheelchairMeshes o;
  o.frame = mergeMeshes(t, frame);
  o.dark = mergeMeshes(t, dark);
  return o;
}

// pram.ts:13 PRAM
constexpr double PR_HANDLE_W = 0.48, PR_GAP = 0.2, PR_COT_LEN = 0.74, PR_COT_W = 0.38, PR_COT_H = 0.27, PR_COT_Y = 0.5, PR_HOOD_LEN = 0.36, PR_HOOD_H = 0.24;
constexpr double PR_REAR_R = 0.15, PR_FRONT_R = 0.11, PR_WHEEL_T = 0.035, PR_TRACK = 0.5, PR_TUBE = 0.013;
constexpr int PR_COT_STEPS = 12, PR_HOOD_ROUND = 16, PR_HOOD_RINGS = 7;
struct PramMeshes { MeshData body, dark; };
// a grid of points, rows closed on themselves, as one smooth surface; `cap`: a flat end at the first / last row
inline MeshData pramShell(const std::vector<std::vector<Vector3>>& rows, bool cap) {
  std::vector<double> pos, nor; std::vector<uint32_t> idx; const uint32_t n = (uint32_t)rows[0].size();
  auto put = [&](const Vector3& v) { pos.insert(pos.end(), {v.x, v.y, v.z}); return (uint32_t)(pos.size() / 3 - 1); };
  for (const auto& r : rows) for (const Vector3& v : r) put(v);
  for (uint32_t i = 0; i + 1 < rows.size(); i++) for (uint32_t k = 0; k < n; k++) { const uint32_t a = i * n + k, b = i * n + (k + 1) % n, c = a + n, d = b + n; idx.insert(idx.end(), {a, b, c, b, d, c}); }
  if (cap) for (const bool last : {false, true}) { const auto& r = last ? rows.back() : rows.front(); Vector3 m; for (const Vector3& v : r) m = m.add(v.scale(1.0 / n)); const uint32_t c = put(m), o = (uint32_t)(pos.size() / 3); for (const Vector3& v : r) put(v);
    for (uint32_t k = 0; k < n; k++) { const uint32_t a = o + k, b = o + (k + 1) % n; if (last) idx.insert(idx.end(), {c, a, b}); else idx.insert(idx.end(), {c, b, a}); } }
  computeNormals(pos, idx, nor); MeshData d; d.pos.v = std::move(pos); d.nor.v = std::move(nor); d.idx.assign(idx.begin(), idx.end()); return d;
}
// pram.ts:22 buildPram: the handle at (hy, hz) in the body's frame
inline PramMeshes buildPram(double hy, double hz) {
  Tree t; std::vector<int> dark; auto mesh = [&](MeshData d) { int m = t.add("m", true); t.nodes[m].data = std::move(d); return m; };
  auto tube = [&](const Vector3& a, const Vector3& b, double r = PR_TUBE) { dark.push_back(mesh(createTube({a, b}, r, 6, true))); };
  const double back = hz + PR_GAP, front = back + PR_COT_LEN, top = PR_COT_Y + PR_COT_H, hw = PR_COT_W / 2, h = PR_COT_H;
  std::vector<std::pair<double, double>> shape;   // the round bottom left to right, then the flat apron
  for (int i = 0; i <= 10; i++) { const double a = PI + (i / 10.0) * PI; shape.push_back({jsCos(a) * hw, h * 0.45 + jsSin(a) * h * 0.45}); } shape.push_back({hw * 0.96, h}); shape.push_back({-hw * 0.96, h});
  std::vector<std::vector<Vector3>> cot, hood;
  for (int i = 0; i <= PR_COT_STEPS; i++) { const double u = (double)i / PR_COT_STEPS * 2 - 1, k = jsMax(0.35, jsPow(1 - jsPow(std::fabs(u), 4), 0.35)); std::vector<Vector3> r; for (const auto& q : shape) r.push_back(Vector3(q.first * k, PR_COT_Y + q.second * k, back + (double)i / PR_COT_STEPS * PR_COT_LEN)); cot.push_back(std::move(r)); }
  for (int i = 0; i <= PR_HOOD_RINGS; i++) { const double b = PI / 2 * i / PR_HOOD_RINGS, z = -jsCos(b) * PR_HOOD_LEN, k = jsMax(0.001, jsSin(b)); std::vector<Vector3> r;   // half an ellipsoid over the handle end, open to the front
    for (int j = 0; j < PR_HOOD_ROUND; j++) { const double a = 2 * PI * j / PR_HOOD_ROUND; r.push_back(Vector3(jsCos(a) * k * PR_COT_W * 0.52, top - 0.02 + jsSin(a) * k * PR_HOOD_H, back + PR_HOOD_LEN * 0.95 + z)); } hood.push_back(std::move(r)); }
  const int cotM = mesh(pramShell(cot, true)), hoodM = mesh(pramShell(hood, false));
  const double rearZ = back + 0.08, frontZ = front - 0.1;
  for (const int s : {-1, 1}) {
    const double x = s * PR_TRACK / 2, fx = s * (PR_TRACK / 2 - 0.03), side = s * (PR_COT_W / 2 + 0.01); const Vector3 joint(side, PR_COT_Y + 0.02, back + PR_COT_LEN * 0.3);
    tube(Vector3(s * PR_HANDLE_W / 2, hy, hz), joint); tube(joint, Vector3(x - s * PR_WHEEL_T, PR_REAR_R, rearZ)); tube(joint, Vector3(fx - s * PR_WHEEL_T, PR_FRONT_R, frontZ));
    tube(Vector3(side, PR_COT_Y + 0.02, back + 0.06), Vector3(side, PR_COT_Y + 0.02, front - 0.08), 0.009);
    const double W[2][3] = {{rearZ, PR_REAR_R, x}, {frontZ, PR_FRONT_R, fx}};
    for (const auto& w : W) for (const bool hub : {false, true}) { const int m = mesh(hub ? createCylinder(w[1] * 0.9, 0.012, 12) : createTorus((w[1] - 0.018) * 2, 0.036, 20)); t.nodes[m].rotation.z = PI / 2; t.nodes[m].position.set(w[2], w[1], w[0]); dark.push_back(m); }
  }
  tube(Vector3(-PR_TRACK / 2, PR_REAR_R, rearZ), Vector3(PR_TRACK / 2, PR_REAR_R, rearZ), 0.008); tube(Vector3(-PR_HANDLE_W / 2 - 0.02, hy, hz), Vector3(PR_HANDLE_W / 2 + 0.02, hy, hz), 0.017);
  PramMeshes o; o.body = mergeMeshes(t, {cotM, hoodM}); o.dark = mergeMeshes(t, dark); return o;
}

// crowd-baked.ts mergedVariant's prop loop: a prop's mesh as a rigid part of a body's merged mesh, `lift` lower (the body stands that much over the ground)
inline MergeSource rigidProp(const MeshData& d, double lift, std::vector<double> colour, int part) {
  MergeSource s; s.positions.assign(d.pos.v.begin(), d.pos.v.end()); s.normals.assign(d.nor.v.begin(), d.nor.v.end()); for (size_t i = 1; i < s.positions.size(); i += 3) s.positions[i] = (float)(s.positions[i] - lift);
  s.indices.assign(d.idx.begin(), d.idx.end()); s.colour = std::move(colour); s.part = part; return s;
}

}  // namespace bmesh
}  // namespace avatarkit
}  // namespace geo
