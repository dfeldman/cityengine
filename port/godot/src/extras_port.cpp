// extras_port.cpp — see extras_port.h. Counterparts: render/cliffs.ts (geo/cliffs.hpp), render/fountains.ts (geo/fountain_pieces.hpp), render/water.ts (geo/water_features.hpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "extras_port.h"
#include "quality.h"
#include "../../geo/cliffs.hpp"
#include "../../geo/fountain_pieces.hpp"
#include "../../geo/beach_surf.hpp"

#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <cstdlib>
#include <set>

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
constexpr double DEG = 3.14159265358979323846 / 180.0;
}

struct ExtrasBuilder::Impl {
  std::vector<geo::boulders::Rock> rocks;
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; std::string root;
  bool doCliffs = true, doFountains = true, doWallace = true, debug = false;
  std::vector<geo::cliffs::Zone> zones; std::optional<double> sea; double blockShare = 0.8;
  struct Placed { geo::fountains::Spec spec; double x = 0, z = 0, rot = 0; int tx = 0, tz = 0; };
  std::vector<Placed> fountains;
  std::unordered_multimap<std::string, geo::fountains::Spec> atLandmark;  // those of a landmark, by its name: they stand where it does
  std::set<std::string> sent;
  bool haveDemo = false; double demoX = 0, demoZ = 0; std::string demoTile;
  long nCliffs = 0, nFountains = 0, nWallace = 0, nSurf = 0;
  bool doSurf = true; std::vector<geo::beachsurf::Run> surfRuns;  // game.ts:990 beachSurfLayer: the beach + rock runs (GP_NOSURF=1: the TS `off.has('surf')`)
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }
  void need(TileGround& out, const std::string& key, const std::string& rel) {
    if (sent.count(key)) return;
    sent.insert(key);
    Ref<Image> im = tc::load(root + rel, true);  // (V flipped: rock-material.ts reads the Babylon texture, invertY)
    if (im.is_valid()) out.images.push_back({key, im});
  }
};

ExtrasBuilder::ExtrasBuilder() {}
ExtrasBuilder::~ExtrasBuilder() {}

void ExtrasBuilder::init(const geo::CityData& cd, geo::City& city, const std::string& root) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.root = root; m.debug = envOn("GP_DEBUG");
  if (envOn("GP_NOEXTRAS")) { m.doCliffs = m.doFountains = m.doWallace = false; return; }
  const gq::Cfg& q = gq::cfg();
  m.doCliffs = q.cliffs && !envOn("GP_NOCLIFFS");
  m.doFountains = q.fountains && !envOn("GP_NOFOUNTAINS");
  m.doWallace = q.wallace && !envOn("GP_NOWALLACE");
  m.blockShare = q.cliffBlockShare;
  if (cd.index["sea"].type == geo::Json::Num) m.sea = cd.index["sea"].n;  // (CityData derives it from datumMsl, adapt.ts:32)
  m.doSurf = q.surf && !envOn("GP_NOSURF");
  if (q.boulders) try { m.rocks = geo::boulders::pick(geo::Json::parse(geo::cityReadFile(root + "/public/rocks/index.json"))); } catch (...) {}
  if (m.doSurf && m.sea) m.surfRuns = geo::beachsurf::surfRunsFromIndex(geo::beachsurf::indexShore(cd.index));  // game.ts:658-660, :992
  if (m.doCliffs && cd.index["zones"].type == geo::Json::Arr) {  // game.ts:982 cliffsLayer(scene, index.zones, ...): the zones with props.cliffs (map/adapt.ts:41, cm -> metres)
    for (const geo::Json& zn : cd.index["zones"].a) {
      if (!(zn["props"].has("cliffs") && zn["props"]["cliffs"].type == geo::Json::Bool && zn["props"]["cliffs"].b)) continue;
      geo::cliffs::Zone z;
      for (const geo::Json& v : zn["ring"].a) z.ring.push_back(v.n / 100);
      double x0 = 1e30, z0 = 1e30, x1 = -1e30, z1 = -1e30;
      for (size_t i = 0; i + 1 < z.ring.size(); i += 2) { x0 = std::min(x0, z.ring[i]); x1 = std::max(x1, z.ring[i]); z0 = std::min(z0, z.ring[i + 1]); z1 = std::max(z1, z.ring[i + 1]); }
      z.bbox[0] = x0; z.bbox[1] = z0; z.bbox[2] = x1; z.bbox[3] = z1;
      m.zones.push_back(std::move(z));
    }
  }
  if (m.doCliffs && cd.index["origin"]["lat"].num(0) > 45) {  // (port) no zone of the map gives it: the Belvedere's island in the Buttes-Chaumont, its cliff bare over the lake
    const double la = cd.index["origin"]["lat"].n, lo = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(la * M_PI / 180); geo::cliffs::Zone z; z.bbox[0] = z.bbox[1] = 1e18; z.bbox[2] = z.bbox[3] = -1e18;
    for (const auto& q : {std::pair{48.88030, 2.38293}, {48.88030, 2.38322}, {48.88060, 2.38343}, {48.88116, 2.38343}, {48.88135, 2.38313}, {48.88126, 2.38262}, {48.88123, 2.38218}, {48.88116, 2.38188}, {48.88091, 2.38206}, {48.88072, 2.38233}, {48.88056, 2.38247}, {48.88037, 2.38262}}) {
      const double x = (q.second - lo) * KX, y = (q.first - la) * KZ; z.ring.push_back(x); z.ring.push_back(y); z.bbox[0] = std::min(z.bbox[0], x); z.bbox[1] = std::min(z.bbox[1], y); z.bbox[2] = std::max(z.bbox[2], x); z.bbox[3] = std::max(z.bbox[3], y); }
    m.zones.push_back(std::move(z));
  }
  if (m.doFountains && cd.proj) {  // game.ts:1072 fountainManifest(base, [city, region]): the first that is a JSON array
    for (const std::string& n : {cd.city, cd.profile->id}) {
      if (n.empty()) continue;
      std::string text;
      try { text = geo::cityReadFile(root + "/public/landmarks/" + n + "-fountains.json"); } catch (...) { continue; }
      size_t k = text.find_first_not_of(" \t\r\n");
      if (k == std::string::npos || text[k] != '[') continue;
      std::vector<geo::fountains::Spec> specs = geo::fountains::parseManifest(text);
      if (!envOn("GP_NOGENSTAT")) try { for (auto& s : geo::fountains::parseManifest(geo::cityReadFile(root + "/public/landmarks/" + n + "-fountains-generic.json"))) specs.push_back(std::move(s)); } catch (...) {}   // the generic library's water; its basins are statue entries without a model
      for (geo::fountains::Spec& s : specs) {
        if (!s.hasLatLon) { m.atLandmark.emplace(s.landmark, std::move(s)); continue; }  // raised with it: appendLandmarkWater
        const geo::Point p = cd.proj->toLocal({s.lat, s.lon});
        Impl::Placed pl; pl.x = p.x; pl.z = p.z; pl.rot = s.bearing * DEG; pl.tx = (int)std::floor(p.x / cd.TILE); pl.tz = (int)std::floor(p.z / cd.TILE);
        pl.spec = std::move(s);
        m.fountains.push_back(std::move(pl));
      }
      break;
    }
  }
  if (const char* d = std::getenv("GP_WATERDEMO")) {
    double x = 0, z = 0;
    if (std::sscanf(d, "%lf,%lf", &x, &z) == 2) { m.haveDemo = true; m.demoX = x; m.demoZ = z; m.demoTile = geo::tileKeyStr(std::floor(x / cd.TILE), std::floor(z / cd.TILE)); }
  }
  std::fprintf(stderr, "[extras] cliff zones=%zu fountains=%zu (at a landmark: %zu) sea=%s\n", m.zones.size(), m.fountains.size(), m.atLandmark.size(), m.sea ? "set" : "none");
}

void ExtrasBuilder::appendWater(TileGround& out, const std::vector<geo::water::Feature>& features, double x, double y, double z, double rot, const std::string& name, double scale) {
  geo::water::Meshes ms = geo::water::raise(features);
  const double c = std::cos(rot), s = std::sin(rot);
  struct K { geo::MeshBuilder* b; const char* mat; int pri; };
  for (const K& k : {K{&ms.pool, "waterPool", 1}, K{&ms.splash, "waterSplash", 2}, K{&ms.flow, "waterFlow", 3}}) {  // water.ts:366 alphaIndex pool < splash < flow
    geo::MeshBuilder& b = *k.b;
    if (b.indices.empty()) continue;
    for (size_t i = 0; i + 2 < b.positions.size(); i += 3) {
      const double lx = b.positions[i], ly = b.positions[i + 1], lz = b.positions[i + 2];
      b.positions[i] = x + (lx * c + lz * s) * scale; b.positions[i + 1] = y + ly * scale; b.positions[i + 2] = z + (-lx * s + lz * c) * scale;
    }
    Part p; p.name = std::string("water:") + k.mat + ":" + name; p.mat = k.mat; p.pri = k.pri;
    p.d = pack(b, false);  // CUSTOM0 only (BJS_COLOR)
    out.parts.push_back(std::move(p));
  }
}

/** a fountain's pieces into `mb`, its origin at x, y, z, turned by `rot`; a draped one: each piece over the ground under it */
static void raisePieces(geo::MeshBuilder& mb, const geo::fountains::Spec& s, geo::Terrain& ground, double x, double y, double z, double rot, double scale) {
  using namespace geo::fountains;
  const double c = std::cos(rot), sn = std::sin(rot);
  auto worldX = [&](const P3& p) { return x + p[0] * c * scale + p[2] * sn * scale; };
  auto worldZ = [&](const P3& p) { return z - p[0] * sn * scale + p[2] * c * scale; };
  if (!s.drape) return buildPieces(mb, s.pieces, [&](const P3& p) -> P3 { return {worldX(p), y + p[1] * scale, worldZ(p)}; });
  for (const Piece& piece : s.pieces) {
    const P3& foot = piece.kind == Piece::Arc ? piece.from : piece.kind == Piece::Lip ? piece.a : piece.at;
    const double g = ground.heightAt(worldX(foot), worldZ(foot));
    buildPieces(mb, {piece}, [&](const P3& p) -> P3 { return {worldX(p), g + p[1] * scale, worldZ(p)}; });
  }
}

/** fountains.ts:223 the jets the city's list gives a landmark by its name (the Tuileries' octagon, Versailles' basins, place des Vosges).
 *  Water a builder redrawn here draws itself (the Concorde: all of it; the Innocents: the jets, not the veils) is left out. */
void ExtrasBuilder::appendLandmarkFountains(TileGround& out, const lmk::Output& lm, const std::string& name) {
  const auto [from, to] = I->atLandmark.equal_range(name);
  if (from == to || !I->doFountains) return;
  using geo::fountains::Piece;
  bool jets = false, sheets = false;
  for (const auto& w : lm.water) jets |= w.kind == (int)geo::water::Feature::Jet, sheets |= w.kind == (int)geo::water::Feature::Sheet;
  geo::MeshBuilder mb;
  for (auto it = from; it != to; ++it) {
    geo::fountains::Spec s = it->second;
    auto drawn = [&](const Piece& p) { return p.kind == Piece::Sheet || p.kind == Piece::Lip ? sheets : jets; };
    s.pieces.erase(std::remove_if(s.pieces.begin(), s.pieces.end(), drawn), s.pieces.end());
    raisePieces(mb, s, *I->city->terrain, lm.waterAt[0], lm.waterAt[1], lm.waterAt[2], lm.waterAt[3], lm.waterAt[4]);
  }
  if (mb.indices.empty()) return;
  Part p;
  p.name = "fountain:" + name, p.mat = "fountain", p.pri = 2;
  p.d = pack(mb, false);
  out.parts.push_back(std::move(p)), I->nFountains++;
}

void ExtrasBuilder::appendLandmarkWater(TileGround& out, const lmk::Output& lm, const std::string& name) {
  if (std::getenv("GP_NOLMWATER")) return;
  if (I) appendLandmarkFountains(out, lm, name);
  if (lm.water.empty()) return;
  std::vector<geo::water::Feature> fs;
  for (const lmk::Output::Water& w : lm.water) {
    geo::water::Feature f; f.kind = (geo::water::Feature::Kind)w.kind; f.hasLand = w.hasLand; f.land = w.land; f.width = w.width; f.spread = w.spread; f.out = w.out; f.drop = w.drop; f.y = w.y; f.r = w.r;
    for (int i = 0; i < 3; i++) { f.at[i] = w.at[i]; f.v[i] = w.v[i]; f.a[i] = w.a[i]; f.b[i] = w.b[i]; f.colour[i] = w.colour[i]; }
    for (size_t i = 0; i + 1 < w.ring.size(); i += 2) f.ring.push_back({w.ring[i], w.ring[i + 1], i / 2 < w.ringUp.size() ? w.ringUp[i / 2] : 0.0});
    fs.push_back(std::move(f));
  }
  if (std::getenv("GP_LMWATERLOG")) std::fprintf(stderr, "[extras] landmark water %s: %zu features at %.1f,%.1f,%.1f\n", name.c_str(), fs.size(), lm.waterAt[0], lm.waterAt[1], lm.waterAt[2]);
  appendWater(out, fs, lm.waterAt[0], lm.waterAt[1], lm.waterAt[2], lm.waterAt[3], name, lm.waterAt[4]);
}

void ExtrasBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I) return;
  Impl& m = *I;
  struct { double x0, z0, x1, z1; } const rect{tx * m.TILE, tz * m.TILE, (tx + 1) * m.TILE, (tz + 1) * m.TILE};
  // ---- cliffs.ts: the rock
  if (m.doCliffs && !m.zones.empty()) {
    const geo::cliffs::Zone* hit = nullptr;
    for (const auto& z : m.zones) if (z.bbox[0] < rect.x1 && z.bbox[2] > rect.x0 && z.bbox[1] < rect.z1 && z.bbox[3] > rect.z0) { hit = &z; break; }
    if (hit) {
      std::vector<geo::cliffs::WaterPoly> water; std::vector<geo::cliffs::Way> ways;
      for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {  // near.tile + near.around: the tile and its eight neighbours (tiles.ts:356 nearOf)
        const geo::TileData* t = m.tileAt(geo::tileKeyStr(tx + dx, tz + dz));
        if (!t) continue;
        for (const geo::TileArea& a : t->areas) if (a.kind == "water") { geo::cliffs::WaterPoly w; w.ring = a.ring; w.holes = a.holes; water.push_back(std::move(w)); }
        for (const geo::PackedEdge& e : t->edges) { geo::cliffs::Way w; w.pts = e.points; w.half = (e.width > 0 ? e.width : 2) / 2 + e.walk; ways.push_back(std::move(w)); }  // (TS: (e.width ?? 2) / 2 + (e.walk ?? 0))
      }
      geo::MeshBuilder mb = geo::cliffs::tile(m.zones, *m.city->terrain, m.sea, rect.x0, rect.z0, rect.x1, rect.z1, water, ways, m.blockShare);
      for (const auto& b : geo::boulders::tile(m.rocks, m.zones, *m.city->terrain, m.sea, rect.x0, rect.z0, rect.x1, rect.z1, water, ways)) out.boulders.push_back({m.rocks[(size_t)b.rock].file, b});   // boulders.ts
      if (!mb.indices.empty()) {
        Part p; p.name = "cliffs:" + key; p.mat = "rockFace"; p.pri = 0;
        p.d = pack(mb, true);
        if (m.debug) UtilityFunctions::print(String("GPE ") + String(key.c_str()) + " cliffs tris=" + String::num_int64((int64_t)mb.indices.size() / 3) + " boulders=" + String::num_int64((int64_t)out.boulders.size()));
        out.parts.push_back(std::move(p)); m.nCliffs++;
        m.need(out, "rockGrey", "/public/rocks/textures/rock_grey_diff.jpg");
        m.need(out, "rockCracked", "/public/rocks/textures/rock_cracked_diff.jpg");
        m.need(out, "rockDark", "/public/rocks/textures/rock_dark_diff.jpg");
      }
    }
  }
  // ---- beach-surf.ts:526 beachSurfLayer.build: the surf strip along the coastline in this tile, and the rocks' spray ribbon (group 3, alphaIndex 1 / 2)
  if (m.doSurf && m.sea && !m.surfRuns.empty()) {
    const geo::beachsurf::SurfTile st = geo::beachsurf::surfTile(m.surfRuns, rect.x0, rect.z0, rect.x1, rect.z1, [&](double x, double z) { return m.city->terrain->rawHeightAt(x, z); }, *m.sea);
    const std::string at = geo::jsNumberToString(rect.x0) + "," + geo::jsNumberToString(rect.z0);
    auto add = [&](const geo::beachsurf::SurfMesh& sm, const char* name, int pri) {
      if (sm.idx.empty()) return;
      geo::MeshBuilder mb; mb.positions = sm.pos; mb.uvs = sm.uvs; mb.colors = sm.cols; mb.indices.assign(sm.idx.begin(), sm.idx.end());
      Part p; p.name = std::string(name) + ":" + at; p.mat = name; p.pri = pri;
      p.d = pack(mb, true); p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3; p.mesh = toMesh(p.d, false); p.d = PackedMesh();  // (no LODs: the strip's rows are the wave's sampling)
      if (m.debug) UtilityFunctions::print(String("GPE ") + String(key.c_str()) + " " + name + " tris=" + String::num_int64(p.nt));
      out.parts.push_back(std::move(p));
    };
    add(st.spray, "rockSpray", 2);
    add(st.surf, "beachSurf", 1);
    if (!st.surf.idx.empty()) m.nSurf++;
  }
  // ---- fountains.ts Fountains.update: the specs of this tile (built where they stand; the pool's level is read from the City's water pieces)
  if (m.doFountains && !m.fountains.empty()) {
    geo::MeshBuilder mb;
    for (const Impl::Placed& f : m.fountains) {
      if (f.tx != tx || f.tz != tz) continue;
      const geo::fountains::Spec& s = f.spec;
      double y = 0;
      if (s.onWater) {
        const auto w = m.city->waterLevelAt(f.x + std::sin(f.rot) * s.probe, f.z + std::cos(f.rot) * s.probe);
        if (!w) continue;  // the pool's tile is not in (the TS tries again in 500 ms; here the tile is rebuilt when it arrives)
        y = *w;
      } else y = m.city->terrain->heightAt(f.x, f.z);
      raisePieces(mb, s, *m.city->terrain, f.x, y, f.z, f.rot, 1);
    }
    if (!mb.indices.empty()) {
      Part p; p.name = "fountain:" + key; p.mat = "fountain"; p.pri = 2;
      p.d = pack(mb, false);  // r = kind, g = shimmer: CUSTOM0 (BJS_COLOR)
      if (m.debug) UtilityFunctions::print(String("GPE ") + String(key.c_str()) + " fountain tris=" + String::num_int64((int64_t)mb.indices.size() / 3));
      out.parts.push_back(std::move(p)); m.nFountains++;
    }
  }
  // ---- fountains.ts:263 wallaceLayer: a trickle from every Wallace fountain in this tile (range 1: the tile's own furniture inside its rect), drawn with the fountain (water) material
  if (m.doWallace) {
    const geo::TileData* td = m.tileAt(key);
    geo::MeshBuilder wb;
    if (td) for (const geo::PackedFurniture& f : td->furniture) {
      if (f.kind != "fountain" || !f.wallace) continue;  // (TS: f.kind !== 'fountain' || !f.wallace)
      if (f.x < rect.x0 || f.x >= rect.x1 || f.z < rect.z0 || f.z >= rect.z1) continue;
      const double g = (f.y ? *f.y : m.city->terrain->heightAt(f.x, f.z)) + 0.15;  // (TS: (f.y ?? terrain.heightAt(f.x, f.z)) + 0.15)
      geo::fountains::Piece arc; arc.kind = geo::fountains::Piece::Arc; arc.from = {0, 1.6, 0}; arc.to = {0.02, 0.35, 0}; arc.rise = 0; arc.r = 0.022;
      geo::fountains::buildPieces(wb, {arc}, [&](const geo::fountains::P3& p) -> geo::fountains::P3 { return {f.x + p[0], g + p[1], f.z + p[2]}; });
    }
    if (!wb.indices.empty()) {
      Part p; p.name = "wallace:" + key; p.mat = "fountain"; p.pri = 2;
      p.d = pack(wb, false);  // r = kind (0 flowing), g = shimmer: CUSTOM0, as the fountain part
      if (m.debug) UtilityFunctions::print(String("GPE ") + String(key.c_str()) + " wallace tris=" + String::num_int64((int64_t)wb.indices.size() / 3));
      out.parts.push_back(std::move(p)); m.nWallace++;
    }
  }
  // ---- water.ts demo feed (legion.ts:193 legionFountain's water), GP_WATERDEMO=x,z
  if (m.haveDemo && key == m.demoTile) {
    using geo::water::Feature;
    std::vector<Feature> fs;
    const double R = 8.5, WATER_Y = 0.42; const double TAUc = 6.283185307179586;
    Feature pool; pool.kind = Feature::Pool; pool.y = WATER_Y; pool.colour = {0.2, 0.36, 0.4};
    for (int k = 0; k < 40; k++) { const double a = (k / 40.0) * TAUc; pool.ring.push_back({std::sin(a) * R, std::cos(a) * R}); }
    fs.push_back(pool);
    Feature bowl; bowl.kind = Feature::Pool; bowl.y = 1.22; bowl.colour = {0.22, 0.38, 0.42};
    for (int k = 0; k < 20; k++) { const double a = (k / 20.0) * TAUc; bowl.ring.push_back({std::sin(a) * 1.75, std::cos(a) * 1.75}); }
    fs.push_back(bowl);
    for (int k = 0; k < 12; k++) {
      const double a0 = (k / 12.0) * TAUc, a1 = ((k + 1) / 12.0) * TAUc;
      Feature sh; sh.kind = Feature::Sheet; sh.a = {std::sin(a1) * 1.85, 1.24, std::cos(a1) * 1.85}; sh.b = {std::sin(a0) * 1.85, 1.24, std::cos(a0) * 1.85}; sh.out = 0.5; sh.drop = 1.24 - WATER_Y;
      fs.push_back(sh);
    }
    Feature j1; j1.kind = Feature::Jet; j1.at = {0, 1.3, 0}; j1.v = {0, 8.5, 0}; j1.width = 0.09; j1.spread = 0.55; fs.push_back(j1);
    Feature j2; j2.kind = Feature::Jet; j2.at = {0, 1.3, 0}; j2.v = {0.25, 7.6, 0.15}; j2.width = 0.06; j2.spread = 0.4; fs.push_back(j2);
    for (int k = 0; k < 12; k++) {
      const double a = (k / 12.0) * TAUc, sx = std::sin(a), sz = std::cos(a), r0 = R - 0.2;
      Feature j; j.kind = Feature::Jet; j.at = {sx * r0, 0.45, sz * r0}; j.v = {-sx * 2.6, 4.6, -sz * 2.6}; j.width = 0.035; j.spread = 0.18; fs.push_back(j);
      Feature sp; sp.kind = Feature::Splash; sp.at = {sx * (r0 - 2.5), WATER_Y + 0.01, sz * (r0 - 2.5)}; sp.r = 0.55; fs.push_back(sp);
    }
    Feature sp0; sp0.kind = Feature::Splash; sp0.at = {0, WATER_Y + 0.01, 0}; sp0.r = 2.6; fs.push_back(sp0);
    const double gy = m.city->terrain->heightAt(m.demoX, m.demoZ);
    std::fprintf(stderr, "[extras] water demo at %.0f,%.0f ground y=%.1f\n", m.demoX, m.demoZ, gy);
    appendWater(out, fs, m.demoX, gy, m.demoZ, 0, "demo");
  }
}
}  // namespace gp
