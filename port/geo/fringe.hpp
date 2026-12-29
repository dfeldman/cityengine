// fringe.hpp — src/render/fringe.ts: the city beyond the box as plain massing (massing, asMassing) and the asphalt ribbons of a mid-ring tile (midRoads).
// (NB: not a "soft vegetation edge": fringe.ts draws the far buildings the bake packs as `lod: 'far'` — PackedFringe — one quad per wall in the style's FAR page and the
// building's own roof.) Line-by-line port, TS names kept. The Babylon tail (new Mesh, the materials, renderingGroupId, freeze) is the caller's: massing() returns the meshes the TS
// would build, named as it names them, in its order; the caller gives each its material (see `kind`). facade-material.ts's page layers are the `pageLayer` callback (merge = the TS MERGE
// flag: `?fringemerge=0` / WebGL1 draw the per-style way, which is what the native build uses: walls in `<style>-far`, roofs in `<style>`).
#pragma once
#include "tune.hpp"
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "city_state.hpp"
#include "facade.hpp"
#include "hand_looks.hpp"
#include "jsnum.hpp"
#include "limestone_grade.hpp"
#include "package.hpp"
#include "roofs.hpp"
#include "tile.hpp"

namespace geo {
namespace fringe {

TUNE(double, BAY, 3); TUNE(double, STOREY, 3.3);  // fringe.ts:41 the far page is one bay by one storey
TUNE(double, KIND_WALL_, 0);          // facade-material.ts KIND_WALL
TUNE(double, PAGE_STRIDE, 8);         // facade-material.ts:1164

/** fringe.ts:`PackedFringe & { minHeight?: number }` */
struct Massing : PackedFringe { std::optional<double> minHeight; std::string wall; bool shingled = false; };   // wall: (port) a paint of its own (marin_houses.hpp)

/** a mesh massing() builds: `name` as the TS names it; `style` the facadeMaterial style (`<st>-far` walls, `<st>` roofs) or "" for the merged page material (`pages`: 'far' / 'roof') */
struct NamedMesh { std::string name; std::string style; std::string pages; bool roof = false; MeshBuilder mesh; };

inline std::array<double, 3> rgb(const std::string& h) {  // fringe.ts:`rgb`
  auto d = [&](size_t i) { return (double)std::strtol(h.substr(i, 2).c_str(), nullptr, 16) / 255; };
  return {d(1), d(3), d(5)};
}

/** fringe.ts:massing — Plain massing, walls in the style's far page, roofs in its own, for buildings seen from afar. `profile` supplies the look and palettes (RegionLite). */
inline std::vector<NamedMesh> massing(const std::vector<Massing>& list, const Profile& profile, const std::function<double(double, double)>& heightAt, bool merge,
                                       const std::function<int(const std::string&, const std::string&)>& pageLayer, const std::string& tag) {
  std::vector<NamedMesh> done;
  if (list.empty()) return done;
  MeshBuilder walls, roofsAll;
  std::vector<std::pair<std::string, MeshBuilder>> byStyle, roofs;  // Map insertion order
  auto slot = [](std::vector<std::pair<std::string, MeshBuilder>>& v, const std::string& k) -> MeshBuilder* { for (auto& kv : v) if (kv.first == k) return &kv.second; return nullptr; };
  for (const Massing& given : list) {
    Massing f = given;
    const std::vector<XZ> ringXZ = unpackPoints(f.ring);
    if (ringXZ.size() < 3) continue;
    Ring ring; for (auto& p : ringXZ) ring.push_back({p.x, p.z});
    // a building with no style takes the region's first, rather than throwing out of the frame loop
    if (f.style.empty() || (!profile.buildings.palettes.count(f.style) && !BY_ID.count(f.style))) f.style = "sfapartment";
    const std::vector<Palette>* palettes = areaPalettes(ring[0].x, ring[0].z, f.style);
    if (!palettes) { auto it = profile.buildings.palettes.find(f.style); if (it != profile.buildings.palettes.end()) palettes = &it->second; }
    if (!palettes) palettes = &style(f.style).palettes;
    // the palette the near city gives it (facade.ts planFacade), so a building does not change colour as its tile loads
    const Palette pal = paletteFor(f.id, *palettes);
    const bool graded = profile.buildings.graded;
    std::string wallHex = pal.wall;
    if (auto hl = handLook(f.id, std::nullopt); hl && hl->palette && hl->palette->has("wall") && (*hl->palette)["wall"].type == Json::Str) wallHex = (*hl->palette)["wall"].s;
    if (!f.wall.empty()) wallHex = f.wall;
    Palette gp; gp.wall = wallHex; gp.roof = "#000000";
    const std::array<double, 3> tint = rgb(graded ? gradePalette(gp).wall : wallHex);
    // explicit Z (map format v3) when the city was baked with it: the same rule, decided at bake
    double foot = INFINITY;
    if (f.baseY) foot = *f.baseY;
    else {
      for (const P2& q : ring) foot = jsMin(foot, heightAt(q.x, q.z));
      foot -= 0.3;
    }
    const double top = foot + f.height;
    // a part standing on another (a city building's upper storeys): its walls start at its own floor
    foot += f.minHeight.value_or(0);
    const int wallLayer = merge ? pageLayer("far", f.style) : -1;
    MeshBuilder* out;
    if (wallLayer >= 0) out = &walls;
    else { out = slot(byStyle, f.style); if (!out) { byStyle.emplace_back(f.style, MeshBuilder()); out = &byStyle.back().second; } }
    // the walls: anticlockwise ring, outward normal (uz, -ux); uv in bays and storeys, image v downward
    double run = 0;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2& a = ring[i];
      const P2& b = ring[(i + 1) % ring.size()];
      const double len = jsHypot({b.x - a.x, b.z - a.z});
      if (len < 0.3) continue;
      const double ux = (b.x - a.x) / len;
      const double uz = (b.z - a.z) / len;
      const double u0 = jsRound(run / BAY * 4) / 4;
      const double u1 = u0 + len / BAY;
      const double v = f.height / STOREY;
      out->quad({{{a.x, foot, a.z}, {b.x, foot, b.z}, {b.x, top, b.z}, {a.x, top, a.z}}}, {uz, 0, -ux}, {{{u0, v}, {u1, v}, {u1, 0}, {u0, 0}}}, tint,
                wallLayer >= 0 ? wallLayer * PAGE_STRIDE + KIND_WALL_ : KIND_WALL_ + (f.style == "skyscraper" ? 0.5 : 0));   // (port) half a kind more: a glass wall (buildings.hpp KIND_CURTAIN)
      run += len;
    }
    const int roofLayer = merge ? pageLayer("roof", f.style) : -1;
    MeshBuilder* roof;
    if (roofLayer >= 0) roof = &roofsAll;
    else { roof = slot(roofs, f.style); if (!roof) { roofs.emplace_back(f.style, MeshBuilder()); roof = &roofs.back().second; } }
    const size_t c0 = roof->colors.size();
    RoofSpec rs; rs.shape = f.roof; rs.y = top; rs.height = f.roofHeight;
    const V3 rc{f.roofColour[0], f.roofColour[1], f.roofColour[2]};
    rs.colour = graded ? gradeRoof(rc) : rc; ROOF_SAID = f.shingled ? (int)ROOF_KIND_SLATE : 0;
    buildRoof(*roof, ring, rs);
    ROOF_SAID = 0;
    // (buildRoof tags its roof kind, 3..6, in the alpha: the layer goes above it)
    if (roofLayer >= 0) for (size_t i = c0 + 3; i < roof->colors.size(); i += 4) roof->colors[i] += roofLayer * PAGE_STRIDE;
  }
  for (auto& kv : byStyle) { NamedMesh m; m.name = "fringe:" + kv.first + ":" + tag; m.style = kv.first + "-far"; m.mesh = std::move(kv.second); done.push_back(std::move(m)); }
  for (auto& kv : roofs) { NamedMesh m; m.name = "fringe-roof:" + kv.first + ":" + tag; m.style = kv.first; m.roof = true; m.mesh = std::move(kv.second); done.push_back(std::move(m)); }
  if (merge) {
    { NamedMesh m; m.name = "fringe:all:" + tag; m.pages = "far"; m.mesh = std::move(walls); done.push_back(std::move(m)); }
    { NamedMesh m; m.name = "fringe-roof:all:" + tag; m.pages = "roof"; m.roof = true; m.mesh = std::move(roofsAll); done.push_back(std::move(m)); }
  }
  done.erase(std::remove_if(done.begin(), done.end(), [](const NamedMesh& m) { return m.mesh.indices.empty(); }), done.end());  // `if (out.triangles === 0) continue`
  return done;
}

/** fringe.ts:asMassing — a city building as massing: its tagged or inferred height, from its own floor */
inline Massing asMassing(const PackedBuilding& b) {
  Massing m;
  m.id = b.id; m.ring = b.ring; m.height = b.height ? *b.height : (b.levels ? *b.levels : 5) * 3.2; m.minHeight = b.minHeight; m.style = b.style;
  m.roof = b.roof; m.roofHeight = b.roofHeight; m.roofColour = b.roofColour;
  return m;
}

/** fringe.ts:midRoads — the roads of a mid-ring tile as plain asphalt ribbons (a strip per segment at the street's width and its own graded heights: no kerbs, markings or junction pads).
 *  Not a bridge's or a tunnel's? Raised roads ARE drawn (an embankment); tunnels and landmark-authored or wall-steep ways are not. */
inline MeshBuilder midRoads(const std::vector<PackedEdge>& edges, const std::function<double(double, double)>& heightAt) {
  MeshBuilder out;
  const V3 ASPHALT{0.26, 0.259, 0.263};
  const V3 PATH{0.572, 0.564, 0.549};
  for (const PackedEdge& e : edges) {
    if (!onSurface(e) || e.tunnel) continue;
    if (e.authored || steeperThanWall(e)) continue;
    const std::vector<XZ> pts = unpackPoints(e.points);
    const double half = e.foot ? jsMax(0.8, e.width / 2) : e.width / 2;
    auto y = [&](size_t i) -> double { return (e.heights && i < e.heights->size() ? (*e.heights)[i] : heightAt(pts[i].x, pts[i].z)) + 0.08; };
    for (size_t i = 1; i < pts.size(); i++) {
      const XZ& a = pts[i - 1]; const XZ& b = pts[i];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.05) continue;
      const double nx = -(b.z - a.z) / L * half, nz = (b.x - a.x) / L * half;
      out.quad({{{a.x - nx, y(i - 1), a.z - nz}, {b.x - nx, y(i), b.z - nz}, {b.x + nx, y(i), b.z + nz}, {a.x + nx, y(i - 1), a.z + nz}}}, {0, 1, 0},
               {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, e.foot ? PATH : ASPHALT, 0);
    }
  }
  return out;
}

}  // namespace fringe
}  // namespace geo
