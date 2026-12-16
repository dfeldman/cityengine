// street_mosaics.hpp — src/render/street-mosaics.ts StreetMosaics.build: small tiled tricolore / cocarde inlays set flush in the Paris pavement, ground pieces only
// (one before each town hall, OSM mosaics mapped on the ground, and a share of the bigger paved squares). Line-by-line port, TS names kept, `// street-mosaics.ts:N` tags.
// The Babylon tail (Mesh, ShaderMaterial, the canvas atlas) is the caller's: build() returns the MeshBuilder; the atlas's cell UVs come from port/assets/mosaics/atlas.json
// (tools/mosaics-atlas.mjs, the same layout as the constructor's canvas: COLS 8, ROWS 4, CELL 128, inset 2). `terrain.heightAt` is the template parameter HeightAt.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "carriageways.hpp"
#include "json.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "projection.hpp"
#include "tile.hpp"

namespace geo {
namespace mosaics {

struct MosaicsT {  // street-mosaics.ts:38 MOSAICS
  double squareMin = 250, squareShare = 0.7;
  double squareSize[2] = {1.3, 2.0};
  double lift = 0.1;
  double hallOut[2] = {1.0, 12};
  double hallStep = 0.5;
  std::vector<double> hallSizes{1.4, 1.1, 0.9};
  int range = 1;
  double wallGap = 0.5;
};
inline MosaicsT MOSAICS;

struct UV { double u0 = 0, v0 = 0, u1 = 0, v1 = 0, aspect = 1; };  // :72
struct Given { double x, z; std::string design; double size; bool hall; double id; };  // :95
struct PtXZ { double x, z; };

/** :76 */
inline double hash(double a, double b) {
  int32_t h = imul((double)(toInt32(a) ^ imul(b, (double)0x27d4eb2d)), (double)(int32_t)0x9e3779b1u);
  h ^= (int32_t)((uint32_t)h >> 15);
  h = imul((double)h, (double)(int32_t)0x85ebca6bu);
  const uint32_t r = (uint32_t)(h ^ (int32_t)((uint32_t)h >> 13));
  return (double)r / 4294967296.0;
}
/** :83 */
inline double area2(const std::vector<double>& r) {
  double s = 0; const size_t n = r.size() / 2;
  for (size_t i = 0; i < n; i++) { const size_t j = (i + 1) % n; s += r[2 * i] * r[2 * j + 1] - r[2 * j] * r[2 * i + 1]; }
  return s / 2;
}
inline std::vector<PtXZ> toPts(const std::vector<double>& r) { std::vector<PtXZ> o; for (size_t i = 0; i + 1 < r.size(); i += 2) o.push_back({r[i], r[i + 1]}); return o; }
/** park-planting.ts:330 inside */
inline bool inside(const std::vector<PtXZ>& ring, double x, double z) {
  bool hit = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const PtXZ& a = ring[i]; const PtXZ& b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
  }
  return hit;
}

/** :131 the constructor's `given`: the OSM / hand rows on the ground (r[4] == 1), projected. `data` = public/landmarks/paris-mosaics.json */
inline std::vector<Given> givenOf(const Json& data, const Projection& proj) {
  std::vector<Given> out;
  const Json& dn = data["designs"];
  for (const Json& r : data["rows"].a) {
    if (r.a[4].n != 1) continue;
    const auto p = proj.toLocal({r.a[0].n, r.a[1].n});
    out.push_back({p.x, p.z, dn.a[(size_t)r.a[2].n].s, r.a[3].n, r.a[6].n == 1, r.a[5].n});
  }
  return out;
}

struct Spot { double x, z; std::string design; double size, angle; std::string why; };
struct Rect { double x0, z0, x1, z1; };
struct Result { MeshBuilder mesh; std::vector<Spot> spots; int halls = 0, osm = 0, squares = 0; };

/** :143 build up to the Babylon tail. edges = near.around.edges (every id once), buildings = around.buildings + around.claimedBuildings, areas = around.areas. `mult` = ?mosaics=N */
template <class HeightAt>
inline Result build(const std::vector<Given>& given, const std::map<std::string, UV>& uvOf, const std::vector<const PackedEdge*>& edges,
                    const std::vector<const PackedBuilding*>& buildings, const std::vector<const TileArea*>& areas, HeightAt&& heightAt, const Rect& rect, double mult = 1) {
  Result res;
  const MosaicsT& M = MOSAICS;
  auto inTile = [&](double x, double z) { return x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1; };
  std::vector<PackedEdge> es;
  for (const PackedEdge* e : edges) if (!e->foot) es.push_back(*e);
  const Carriageways roads(es);
  std::vector<std::vector<PtXZ>> blds;
  for (const PackedBuilding* b : buildings) blds.push_back(toPts(b->ring));
  std::vector<std::vector<PtXZ>> water, pavedPts; std::vector<const TileArea*> paved;
  for (const TileArea* a : areas) {
    if (a->kind == "water") water.push_back(toPts(a->ring));
    if (a->kind == "paved") { paved.push_back(a); pavedPts.push_back(toPts(a->ring)); }
  }
  auto inBuilding = [&](double x, double z) { for (const auto& r : blds) if (inside(r, x, z)) return true; return false; };
  auto inPaved = [&](double x, double z) { for (const auto& r : pavedPts) if (inside(r, x, z)) return true; return false; };
  auto inWater = [&](double x, double z) { for (const auto& r : water) if (inside(r, x, z)) return true; return false; };
  auto okPoint = [&](double x, double z) -> bool { return !roads.inside(x, z, 0.35) && (roads.onPaving(x, z, 0.4) || inPaved(x, z)) && !inBuilding(x, z) && !inWater(x, z); };
  auto okSpot = [&](double x, double z, double s, double a) -> bool {
    const double c = std::cos(a), si = std::sin(a), h = s / 2;
    const double uv[9][2] = {{0, 0}, {h, h}, {-h, h}, {-h, -h}, {h, -h}, {h, 0}, {-h, 0}, {0, h}, {0, -h}};
    for (const auto& q : uv) if (!okPoint(x + q[0] * c - q[1] * si, z + q[0] * si + q[1] * c)) return false;
    return true;
  };
  std::vector<Spot>& spots = res.spots;

  // :172 town halls and mapped ground mosaics
  for (const Given& g : given) {
    if (g.x < rect.x0 - 40 || g.x > rect.x1 + 40 || g.z < rect.z0 - 40 || g.z > rect.z1 + 40) continue;
    bool have = false; Spot best{};
    const std::vector<PtXZ>* ring = nullptr;
    for (const auto& r : blds) if (inside(r, g.x, g.z)) { ring = &r; break; }
    if (g.hall) {
      std::vector<const std::vector<PtXZ>*> cand;
      if (ring) cand.push_back(ring); else for (const auto& r : blds) cand.push_back(&r);
      struct Wall { double mx, mz, nx, nz, len; };
      std::vector<Wall> walls;
      for (const auto* r : cand) for (size_t i = 0; i < r->size(); i++) {
        const PtXZ& a = (*r)[i]; const PtXZ& b = (*r)[(i + 1) % r->size()];
        const double len = jsHypot({b.x - a.x, b.z - a.z});
        if (len < 2.5) continue;
        const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
        if (!ring && jsHypot({mx - g.x, mz - g.z}) > 40) continue;
        walls.push_back({mx, mz, (b.z - a.z) / len, -(b.x - a.x) / len, len});
      }
      std::stable_sort(walls.begin(), walls.end(), [](const Wall& p, const Wall& q) { return p.len > q.len; });
      bool done = false;
      for (double s : M.hallSizes) {
        for (size_t wi = 0; wi < std::min<size_t>(walls.size(), 10) && !done; wi++) {
          const Wall& w = walls[wi];
          for (double d = M.hallOut[0]; d <= M.hallOut[1]; d += M.hallStep) {
            const double x = w.mx + w.nx * d, z = w.mz + w.nz * d, a = std::atan2(w.nz, w.nx);
            if (okSpot(x, z, s, a)) { best = {x, z, g.design, s, a, "hall"}; have = true; done = true; break; }
          }
        }
        if (done) break;
      }
    } else {
      const double offs[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      for (const auto& o : offs) if (okSpot(g.x + o[0], g.z + o[1], g.size, 0)) { best = {g.x + o[0], g.z + o[1], g.design, g.size, 0, "osm"}; have = true; break; }
    }
    if (have && inTile(best.x, best.z)) spots.push_back(best);
  }

  // :210 squares
  static const char* FLAG_DESIGNS[5] = {"flag32", "cocarde", "heartTri", "flag21", "flagSquare"};
  for (size_t k = 0; k < paved.size(); k++) {
    const TileArea& a = *paved[k];
    const auto& ring = pavedPts[k];
    if (std::fabs(area2(a.ring)) < M.squareMin) continue;
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const PtXZ& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
    const double key = jsRound((x0 + x1) / 2) * 7919 + jsRound((z0 + z1) / 2);
    if (hash(key, 11) >= M.squareShare * (mult != 0 ? mult : 1)) continue;
    const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
    std::vector<std::array<double, 2>> tries;
    for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) tries.push_back({cx + i * (x1 - x0) / 5, cz + j * (z1 - z0) / 5});
    std::stable_sort(tries.begin(), tries.end(), [&](const std::array<double, 2>& p, const std::array<double, 2>& q) { return jsHypot({p[0] - cx, p[1] - cz}) < jsHypot({q[0] - cx, q[1] - cz}); });
    const double size = M.squareSize[0] + (M.squareSize[1] - M.squareSize[0]) * hash(key, 13);
    const double angle = hash(key, 17) * M_PI;
    for (const auto& t : tries) {
      if (!inside(ring, t[0], t[1]) || !inTile(t[0], t[1])) continue;
      if (!okSpot(t[0], t[1], size + M.wallGap, angle)) continue;
      spots.push_back({t[0], t[1], FLAG_DESIGNS[(size_t)std::floor(hash(key, 19) * 5)], size, angle, "square"});
      break;
    }
  }

  // :232 the quads
  for (const Spot& s : spots) {
    auto it = uvOf.find(s.design);
    if (it == uvOf.end()) continue;
    const UV& uv = it->second;
    const bool lng = uv.aspect >= 1;
    const double w = lng ? s.size : s.size * uv.aspect, h = lng ? s.size / uv.aspect : s.size;
    const double c = std::cos(s.angle), si = std::sin(s.angle);
    auto P = [&](double u, double v) -> V3 { const double x = s.x + u * c - v * si, z = s.z + u * si + v * c; return {x, heightAt(x, z) + M.lift, z}; };
    res.mesh.quad({{P(-w / 2, -h / 2), P(w / 2, -h / 2), P(w / 2, h / 2), P(-w / 2, h / 2)}}, {0, 1, 0},
                  {{{uv.u0, uv.v1}, {uv.u1, uv.v1}, {uv.u1, uv.v0}, {uv.u0, uv.v0}}}, {1, 1, 1}, 0);
    if (s.why == "hall") res.halls++; else if (s.why == "osm") res.osm++; else res.squares++;
  }
  return res;
}

}  // namespace mosaics
}  // namespace geo
