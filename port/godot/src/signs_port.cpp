// signs_port.cpp — see signs_port.h. Counterparts: render/signs.ts Signs.build (geo/signs.hpp), game.ts:1250-1273 its wiring, the lettering geo/sign_letters.hpp.
#include "tune.hpp"
#include <map>
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "signs_port.h"
#include "../../geo/landmark_shops.hpp"
#include "letters_port.h"
#include "quality.h"
#include "landmarks_port.h"
#include "../../geo/signs.hpp"
#include "../../geo/landmark_signs.hpp"
#include "../../geo/landmark_extruded.hpp"
#include "../../geo/sign_letters.hpp"
#include "../../geo/shop_signs.hpp"
#include "../../geo/shop_display.hpp"
#include "../../geo/prepare.hpp"
#include "../../geo/ride/graph.hpp"
#include "../../geo/ride/stairs.hpp"
#include "../../geo/shop_interiors.hpp"

#include <cstdio>
#include <cstdlib>
#include <deque>
#include "lamp_glow.hpp"
#include <mutex>
#include <set>

namespace gp {
using namespace godot;
namespace sg = geo::signs;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
/** how many built tiles' drawn walls are kept (a tile's signs read its own buildings' walls and its neighbours') */
constexpr size_t WALL_TILES = 160;
/** the lettering's lift off its board along the board's normal (m): over the board in depth, under anything a metre off */
TUNE(double, LETTER_LIFT, 0.006);
TUNE(double, CAP_RING, 6);  // city.ts:150 MID (the far ring, tiles): signCut's cap is MID * TILE

std::string fmtInk(const sg::Tint& t, bool cull) {
  char b[96]; std::snprintf(b, sizeof b, "shopSign:%.4f,%.4f,%.4f:%c", t[0], t[1], t[2], cull ? 'c' : 'n');
  return b;
}
}  // namespace

struct SignsBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = false, debug = false, letters = true;
  std::string cityId, root;
  sg::RegionSigns reg;
  std::unique_ptr<sg::Signs> signs;
  geo::poi_fronts::Decider fronts;  // which building each fronts: asked by the buildings' step, read again here
  geo::pois::Index places;  // the real shops (pois.bin, port/tools/poi-bake.py); empty without the file
  geo::letters::Glyphs glyphs, glyphsLm, glyphsShop;  // glyphsLm: the landmark signs' page (glyphs-lm.json)
  std::atomic<long> nLmSigns{0}, nLmQuads{0}, nLmSkipped{0};
  std::vector<sg::Destination> destinations;
  std::set<double> noSign;  // geo/landmark_shops.hpp
  std::vector<std::vector<geo::XZ>> districts;
  geo::ParkStyle parkStyle;
  std::mutex parkMu; std::map<std::string, geo::park::Mask> parkMasks;
  std::mutex mu;  // the walls, the Signs object
  std::atomic<geo::shop_interiors::Registry*> shop{nullptr};  // signs.ts:633 the shops behind the signs (shop_interiors_port.h)
  std::map<double, std::vector<geo::DrawnWall>> walls;
  std::map<std::string, std::vector<double>> wallsOfTile;
  std::deque<std::string> wallOrder;
  std::atomic<long> nTiles{0}, nBoards{0}, nBlades{0}, nCorners{0}, nPlates{0}, nLetters{0}, nTris{0}, nUnrecorded{0}, nNoRoom{0};
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }
  /** game.ts:1267 parkMap.contains(x, z, TILE) (as road_signs_port.cpp) */
  bool inPark(double x, double z) {
    const std::string k = geo::tileKeyStr(std::floor(x / TILE), std::floor(z / TILE));
    geo::park::Mask m;
    { std::lock_guard<std::mutex> g(parkMu);
      auto it = parkMasks.find(k);
      if (it == parkMasks.end()) {
        const geo::TileData* t = tileAt(k);
        it = parkMasks.emplace(k, t ? geo::park::parkMask(t->areas, parkStyle.minPieceM2, t->buildings.size()) : geo::park::Mask()).first;
      }
      m = it->second; }
    return m ? m(x, z) : false;
  }
  bool inChinatown(double x, double z) const {
    for (const auto& r : districts) {
      bool c = false;
      for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) c = !c;
      if (c) return true;
    }
    return false;
  }
  void makeSigns(const std::vector<sg::SignedJunction>& junctions) {
    signs.reset(new sg::Signs(cityId, reg, junctions, noSign, [this](double x, double z) { return inPark(x, z); }, [this](double x, double z) { return inChinatown(x, z); }, TILE));
    signs->destinations = destinations;
  }
};

SignsBuilder::SignsBuilder() {}
SignsBuilder::~SignsBuilder() {}
geo::poi_fronts::Decider* SignsBuilder::decider() const { return I && I->fronts.on() ? &I->fronts : nullptr; }
bool SignsBuilder::on() const { return I && I->on; }
void SignsBuilder::setShopRegistry(geo::shop_interiors::Registry* r) { if (I) I->shop = r; }
long SignsBuilder::builtSigns() const { return I ? I->nBoards.load() : 0; }

void SignsBuilder::init(const geo::CityData& cd, geo::City& city, const std::string& root) {
  I.reset(new Impl()); Impl& m = *I;
  m.root = root; m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG") || envOn("GP_SIGNDEBUG");
  m.letters = gq::cfg().signLetters != 0;
  m.cityId = cd.index["id"].type == geo::Json::Str ? cd.index["id"].s : cd.city;
  m.reg = sg::regionSigns(cd.regions, cd.regionId);
  m.parkStyle = geo::parkStyleOf(cd.regions, cd.regionId);
  if (!envOn("GP_NOPOIS") && !envOn("GP_NOPOI")) {
    // tools/poi/build.py's file (the registers added, geo/poi_bays.hpp), else tools/poi-bake.py's; neither: the tile's own pois
    try { m.places.parse(geo::cityReadFile(root + "/port/assets/poi/" + cd.city + ".bin")); } catch (const std::exception&) {}
    if (m.places.empty()) try { m.places.parse(geo::cityReadFile(root + "/public/cities/" + cd.city + "/pois.bin")); } catch (const std::exception&) {}
    if (!m.places.empty() && std::fabs(m.places.originLat - cd.index["origin"]["lat"].n) + std::fabs(m.places.originLon - cd.index["origin"]["lon"].n) > 1e-7) m.places = geo::pois::Index();  // another bake's frame
    if (m.reg.roadPaint != "paris" && !m.places.empty()) { const int n = geo::shop_names_sf::christen(m.places); if (m.debug) std::fprintf(stderr, "[signs] %d places with only their trade for a name got one\n", n); }
    if (m.reg.roadPaint == "paris") geo::shop_names_sf::know(m.places);
    if (m.debug) std::fprintf(stderr, "[signs] %zu real places (assets/poi, else pois.bin)\n", m.places.count);
  }
  m.fronts.init(m.places, m.reg.roadPaint == "paris", m.reg.palettes);
  m.fronts.taken = [&cd](double x, double z) { return geo::landmark_shops::inLandmark(cd, x, z); };
  m.noSign = geo::landmark_shops::noSign(geo::landmarkManifest(root + "/public/landmarks", m.cityId, cd.regionId));
  if (!gq::cfg().shopSigns || envOn("GP_NOSIGNS")) return;  // game.ts:1266 off 'signs'
  try {
    const geo::Json g = geo::Json::parse(geo::cityReadFile(root + "/port/assets/signs/glyphs.json"));
    m.glyphs = geo::letters::Glyphs::fromJson(g);
    // game.ts:1270 Paris's wayfinding boards name its stations (stations.ts, carried in the glyph file)
    if (cd.regionId == "paris" && cd.proj)
      for (const geo::Json& s : g["stations"].a) { const geo::Point p = cd.proj->toLocal({s["lat"].n, s["lon"].n}); m.destinations.push_back({s["name"].s, p.x, p.z}); }
  } catch (const std::exception& e) { UtilityFunctions::printerr(String("signs glyphs: ") + e.what()); m.letters = false; }
  try { m.glyphsLm = geo::letters::Glyphs::fromJson(geo::Json::parse(geo::cityReadFile(root + "/port/assets/signs/glyphs-lm.json"))); m.glyphsShop = geo::letters::Glyphs::fromJson(geo::Json::parse(geo::cityReadFile(root + "/port/assets/signs/glyphs-shop.json"))); }
  catch (const std::exception& e) { UtilityFunctions::printerr(String("landmark sign glyphs: ") + e.what()); }
  // game.ts:1260 Chinatown's rings (region shopDistricts), projected
  const geo::Json* own = cd.regions.find(cd.regionId);
  const geo::Json* sd = own ? own->find("shopDistricts") : nullptr;
  if (!sd || sd->type != geo::Json::Arr) { const geo::Json* base = cd.regions.find("default"); sd = base ? base->find("shopDistricts") : nullptr; }
  if (sd && sd->type == geo::Json::Arr && cd.proj)
    for (const geo::Json& d : sd->a) {
      if (d["lang"].type != geo::Json::Str || d["lang"].s != "zh") continue;
      std::vector<geo::XZ> ring;
      for (const geo::Json& ll : d["ring"].a) { const geo::Point p = cd.proj->toLocal({ll.a[0].n, ll.a[1].n}); ring.push_back({p.x, p.z}); }
      m.districts.push_back(std::move(ring));
    }
  m.makeSigns({});
  m.on = true;
}

void SignsBuilder::setJunctions(const geo::ride::RideGraph& rides) {
  if (!I || !I->on) return;
  std::vector<sg::SignedJunction> junctions;
  for (const geo::ride::Node& now : rides.nodeList) {
    if (!rides.findNode(now.id) || now.edges.empty()) continue;
    const geo::ride::RideGraph& map = geo::ride::asMapped(rides, now.id); const geo::ride::Node& node = *map.findNode(now.id);   // (stairs closed to bikes keep their corner's signs)
    bool two = false;
    for (geo::ride::Id arr : node.edges) if (geo::ride::rideExits(map, node.id, arr).size() >= 2) { two = true; break; }
    if (!two) continue;
    sg::SignedJunction j; j.at = {node.at.x, node.at.z};
    for (geo::ride::Id eid : node.edges) {
      const geo::ride::RideEdge* e = map.findEdge(eid);
      if (!e || e->name.empty()) continue;
      j.arms.push_back({e->name, geo::ride::departureBearing(map, e->id, node.id), e->width, e->walk});
    }
    if (!j.arms.empty()) junctions.push_back(std::move(j));
  }
  std::lock_guard<std::mutex> g(I->mu);
  I->makeSigns(junctions);
  if (I->debug) std::fprintf(stderr, "[signs] %zu junctions\n", junctions.size());
}

void SignsBuilder::addWalls(const std::string& key, std::map<double, std::vector<geo::DrawnWall>>&& drawn) {
  if (!I || !I->on) return;
  Impl& m = *I;
  std::lock_guard<std::mutex> g(m.mu);
  auto old = m.wallsOfTile.find(key);
  if (old == m.wallsOfTile.end()) m.wallOrder.push_back(key);
  std::vector<double>& ids = m.wallsOfTile[key];
  ids.clear();
  for (auto& kv : drawn) { ids.push_back(kv.first); m.walls[kv.first] = std::move(kv.second); }
  while (m.wallOrder.size() > WALL_TILES) {  // city.ts:3766 the walls go with their tile
    const std::string k = m.wallOrder.front(); m.wallOrder.pop_front();
    for (double id : m.wallsOfTile[k]) m.walls.erase(id);
    m.wallsOfTile.erase(k);
  }
}

void SignsBuilder::landmarkSigns(const std::string& name, int tx, int tz, const lmk::Output& lm, TileGround& out) {
  if (!I || !I->on || lm.signs.empty() || I->glyphsLm.lm.empty()) return;
  Impl& m = *I;
  std::map<int, std::pair<geo::MeshBuilder, geo::MeshBuilder>> byCut;  // landmarks.ts:1954 signCut(h, MID * TILE) metres -> the signs sharing that gate (cull, both)
  geo::MeshBuilder deep;  // the big flat names, set with depth (letters_port.h)
  geo::MeshBuilder ext;  // ext: the extruded signs' lettering and bulbs (landmarks.ts loadSignModel), one part of plain geometry
  long quads = 0, skipped = 0, extTris = 0;
  for (const lmk::Output::Sign& q : lm.signs) {
    geo::PlacedSign ps; geo::SignSpec& sp = ps.spec;
    sp.type = q.type; sp.text = q.text; sp.model = q.model; sp.face = q.face; sp.weight = q.weight; sp.lit = q.lit; sp.h = q.h;
    auto col = [](const double* c) { return geo::V3{c[0], c[1], c[2]}; };
    if (q.hasColour) sp.colour = col(q.colour);
    if (q.hasPanel) sp.panel = col(q.panel);
    if (q.hasHalo) sp.halo = col(q.halo);
    if (q.hasStandoff) sp.standoff = q.standoff;
    if (q.hasW) sp.w = q.w;  // (the model's metres: build() scales the quad by `scale` once)
    if (q.hasTracking) sp.tracking = q.tracking;
    if (q.italic) sp.italic = true;
    if (q.vertical) sp.vertical = true;
    if (q.twoSided) sp.twoSided = true;
    sp.hasRing = q.hasRing; if (q.hasBelow) sp.ringBelow = q.below;
    ps.x = q.x; ps.y = q.y; ps.z = q.z; ps.heading = q.heading;
    if (q.type == "extruded") {  // landmarks.ts:1975 the GLB tools/signgen baked, here port/assets/signs/ext-<name>.bin (port/tools/sign-extruded.mjs)
      long t = 0;
      if (!q.model.empty()) {
        try { t = geo::landmark_extruded::append(geo::cityReadFile(m.root + "/port/assets/signs/" + geo::landmark_extruded::assetOf(q.model)), ps, q.scale, ext); }
        catch (const std::exception& e) { UtilityFunctions::printerr(String("extruded sign ") + String(q.model.c_str()) + ": " + e.what()); }
      }
      if (m.debug) std::fprintf(stderr, "[lmsigns] extruded '%s' %s at x=%.1f y=%.1f z=%.1f heading=%.2f: %ld tris\n", q.text.c_str(), q.model.c_str(), q.x, q.y, q.z, q.heading, t);
      extTris += t; if (!t) skipped++;
      continue;
    }
    if (letters::flat(name, ps, q.scale, deep)) continue;
    const int cutM = (int)std::lround(std::min(CAP_RING * m.TILE, std::max(90.0, 220.0 * q.h)));  // signage.ts:197 signCut
    std::pair<geo::MeshBuilder, geo::MeshBuilder>& bc = byCut[cutM];
    geo::MeshBuilder& cull = bc.first; geo::MeshBuilder& both = bc.second;
    const size_t c0 = cull.vertexCount(), b0 = both.vertexCount();
    const int n = geo::landmark_signs::build(m.glyphsLm, ps, q.scale, cull, both);
    for (geo::MeshBuilder* mb : {&cull, &both}) {  // the sign's anchor (x, z), the TS frame, for the shader's distance gate (landmarks.ts:1957 gated at the SIGN)
      const size_t from = mb == &cull ? c0 : b0;
      mb->uvs2.resize(mb->vertexCount() * 2, 0.0);
      for (size_t i = from; i < mb->vertexCount(); i++) { mb->uvs2[i * 2] = q.x; mb->uvs2[i * 2 + 1] = q.z; }
    }
    if (m.debug && (q.lit != "none" || std::getenv("GP_SIGNDEBUG")) && n >= 0) std::fprintf(stderr, "[lmsigns] lit %s '%s' at x=%.1f y=%.1f z=%.1f heading=%.2f h=%.2f cut=%d\n", q.lit.c_str(), q.text.c_str(), q.x, q.y, q.z, q.heading, q.h, cutM);
    if (n < 0) skipped++; else quads += n;
  }
  letters::push(name, deep, out);
  if (!ext.indices.empty()) {
    Part p; p.name = "lmextruded:" + name; p.mat = "cartoonStatic"; p.tag = "solid"; p.pri = 0;  // the lettering lit like a landmark's own surfaces; the bulbs carry EMIT
    p.d = pack(ext, true);
    p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3;
    p.mesh = toMesh(p.d, false);
    p.d = PackedMesh();
    out.parts.push_back(std::move(p));
  }
  m.nLmSigns += (long)lm.signs.size() - skipped; m.nLmQuads += quads; m.nLmSkipped += skipped;
  long tris = 0;
  for (auto& kv : byCut) for (int two = 0; two < 2; two++) {
    geo::MeshBuilder& mb = two ? kv.second.second : kv.second.first;
    if (mb.indices.empty()) continue;
    Part p; p.name = "lmsigns:" + name; p.mat = std::string(two ? "lmSign:n:" : "lmSign:c:") + std::to_string(kv.first); p.pri = 0;
    p.d = pack(mb, false);
    p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3;
    p.mesh = toMesh(p.d, false);
    p.d = PackedMesh();
    tris += (long)mb.indices.size() / 3;
    out.parts.push_back(std::move(p));
  }
  if (m.debug) std::fprintf(stderr, "[lmsigns] %s: %zu signs, %ld skipped (extruded or no glyphs), %ld quads, %ld tris\n", name.c_str(), lm.signs.size(), skipped, quads, tris);
}

void SignsBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  const geo::TileData* own = m.tileAt(key);
  if (!own) return;
  // tiles.ts:356 nearOf over the loaded tiles: the 3x3's edges (each id once) and buildings
  sg::TileIn tin; tin.key = key; tin.pois = &own->pois; tin.landmarks = &own->landmarks; tin.places = &m.places;
  const auto fronts = m.fronts.on() ? m.fronts.get(key) : nullptr; tin.fronts = fronts.get();  // (what this tile's buildings were built by)
  std::set<double> seen;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (!t) continue;
    for (const geo::PackedEdge& e : t->edges) if (seen.insert(e.id).second) tin.edges.push_back(&e);
    for (const geo::PackedBuilding& b : t->buildings) tin.buildings.push_back(&b);
  }
  geo::Terrain& terrain = *m.city->terrain;
  const sg::HeightAt hAt = [&terrain](double x, double z) { return terrain.heightAt(x, z); };
  std::lock_guard<std::mutex> g(m.mu);
  const sg::WallsOf wallsOf = [&m](double id) -> const std::vector<geo::DrawnWall>* { auto it = m.walls.find(id); return it == m.walls.end() ? nullptr : &it->second; };
  sg::Atlases A(m.reg);
  const sg::Result r = m.signs->build(A, tin, tx * m.TILE, tz * m.TILE, (tx + 1) * m.TILE, (tz + 1) * m.TILE, hAt, wallsOf);
  // signs.ts:631 the shop behind each sign shows its trade (shop-interiors.ts registerShopFront; hung's `real` ones carry the OSM tag in the TS, which the packed POI here has none of)
  if (geo::shop_interiors::Registry* sr = m.shop.load()) {
    sr->dropShopFronts(key);
    for (const sg::Hung& h : r.hung) {  // (a shop the walls were built for: its own stretch of the wall, not the board's)
      const bool own = h.t1 > h.t0; const sg::Frame f = sg::wallFrame(*h.wall); const double t = (h.t0 + h.t1) / 2;
      sr->registerShopFront(key, own ? h.wall->ax + f.ux * t : h.spot.x, own ? h.wall->az + f.uz * t : h.spot.z, h.name, own ? std::max(1.5, (h.t1 - h.t0) / 2) : std::max(2.0, std::min(4.0, h.wall->len * 0.5)), h.spot.nx, h.spot.nz, h.trade.empty() ? std::string() : "=" + h.trade);
    }
    for (const sg::Result::Room& q : r.rooms) sr->registerShopFront(key, q.x, q.z, q.name, std::max(1.5, q.half), q.nx, q.nz, "=" + q.trade);
    sr->shopFrontsChanged();
  }
  if (r.meshes.empty() && r.fascias.empty()) return;
  // one builder per look (ink, culling); every text quad's board goes plain and its lettering is laid over it
  std::vector<std::pair<std::string, geo::MeshBuilder>> looks;
  auto lookOf = [&](const std::string& mat) -> geo::MeshBuilder& {
    for (auto& l : looks) if (l.first == mat) return l.second;
    looks.push_back({mat, geo::MeshBuilder()});
    return looks.back().second;
  };
  const geo::letters::Glyphs& G = m.glyphs;
  const geo::V2 blankUV{G.blank[0] / G.W, G.blank[1] / G.H};
  long letterQuads = 0;
  std::vector<geo::letters::GQuad> gq;
  for (const sg::SignMesh& sm : r.meshes) {
    const sg::TextAtlas& at = *sm.atlas;
    geo::MeshBuilder& o = lookOf(fmtInk(at.ink, at.cull));
    const geo::MeshBuilder& src = sm.mesh;
    const size_t nq = src.vertexCount() / 4;
    for (size_t q = 0; q < nq; q++) {
      const size_t v = q * 4;
      std::array<geo::V3, 4> P; std::array<geo::V2, 4> Q;
      for (int i = 0; i < 4; i++) { P[i] = {src.positions[(v + i) * 3], src.positions[(v + i) * 3 + 1], src.positions[(v + i) * 3 + 2]}; Q[i] = {src.uvs[(v + i) * 2], src.uvs[(v + i) * 2 + 1]}; }
      const geo::V3 n{src.normals[v * 3], src.normals[v * 3 + 1], src.normals[v * 3 + 2]};
      const geo::V3 tint{src.colors[v * 4], src.colors[v * 4 + 1], src.colors[v * 4 + 2]};
      const double kind = src.colors[v * 4 + 3];
      // the board itself, plain (the glyph page's black block: the tint shows); then its text, if its cell holds one
      const size_t b0 = o.vertexCount();
      o.quad(P, n, {blankUV, blankUV, blankUV, blankUV}, tint, kind);
      // (the source's own winding, which a degenerate quad — the carotte's — decides by its first triangle as the TS did)
      for (size_t k = 0; k < 6; k++) o.indices[o.indices.size() - 6 + k] = (uint32_t)b0 + (src.indices[q * 6 + k] - (uint32_t)v);
      if (!m.letters) continue;
      const double uc = (Q[0][0] + Q[1][0] + Q[2][0] + Q[3][0]) / 4, vc = (Q[0][1] + Q[1][1] + Q[2][1] + Q[3][1]) / 4;
      const std::string text = at.textAt(sm.page, uc, vc);
      if (text.empty()) continue;
      gq.clear();
      geo::letters::letter(G, at.draw, text, gq);
      if (gq.empty()) continue;
      // cell pixels -> page UV -> this quad's (s, t) along P0->P1 and P0->P3 (every sign quad is a parallelogram with its cell's corners)
      const double cx0 = std::floor(uc * at.pageW / at.cellW) * at.cellW, cy0 = std::floor(vc * at.pageH / at.cellH) * at.cellH;
      const double a = Q[1][0] - Q[0][0], b = Q[3][0] - Q[0][0], c = Q[1][1] - Q[0][1], d = Q[3][1] - Q[0][1];
      const double det = a * d - b * c;
      if (std::fabs(det) < 1e-12) continue;
      auto world = [&](const std::array<double, 2>& px) {
        const double du = (cx0 + px[0]) / at.pageW - Q[0][0], dv = (cy0 + px[1]) / at.pageH - Q[0][1];
        const double s = (d * du - b * dv) / det, t = (-c * du + a * dv) / det;
        geo::V3 w;
        for (int k = 0; k < 3; k++) w[k] = P[0][k] + s * (P[1][k] - P[0][k]) + t * (P[3][k] - P[0][k]) + n[k] * LETTER_LIFT;
        return w;
      };
      for (const geo::letters::GQuad& gl : gq) {
        o.quad({world(gl.p[0]), world(gl.p[1]), world(gl.p[2]), world(gl.p[3])}, n, {geo::V2{gl.uv[0][0], gl.uv[0][1]}, geo::V2{gl.uv[1][0], gl.uv[1][1]},
               geo::V2{gl.uv[2][0], gl.uv[2][1]}, geo::V2{gl.uv[3][0], gl.uv[3][1]}}, tint, kind);
        letterQuads++;
      }
    }
  }
  // the shops the walls were built for (geo/shopfront.hpp): their signs and blades, each with its letters fitted to it (geo/shop_signs.hpp)
  geo::MeshBuilder fascia, gleam, lines; scriptsHere(m.root, m.reg.roadPaint == "paris");   // gleam: their light on the pavement after dark
  const geo::letters::Glyphs& L = m.glyphsShop;   // (tools/sign-fonts.py)
  if (m.letters && L.ok()) for (const auto& f : r.fascias) {
    const geo::DrawnWall& w = *f.wall; const sg::Frame q = sg::wallFrame(w); const geo::shop_signs::Place at{w.ax, w.az, q.ux, q.uz, q.nx, q.nz, w.base, w.shopY0}; geo::shop_signs::Rect box; const bool paris = m.reg.roadPaint == "paris";
    geo::shop_signs::build(fascia, L, at, f.span, f.name, paris, box); geo::shop_signs::blade(fascia, L, at, f.span, f.name, paris, w.shopY0, box); geo::shop_signs::extras(fascia, L, at, f.span, f.name, paris, box); static const bool bare = std::getenv("GP_NOGLASS") != nullptr; if (!bare) geo::shop_display::glass(fascia, L, at, f.span, f.name, paris); geo::shop_display::chalk(fascia, L, at, f.span, paris);
    scriptLine(lines, w, f.span);
    if (geo::glowWanted()) geo::shop_signs::gleam(gleam, at, f.span, hAt);
  }
  if (m.letters && L.ok()) for (const auto& f : r.painted) { const sg::Frame q = sg::wallFrame(*f.wall); geo::shop_signs::painted(fascia, L, {f.wall->ax, f.wall->az, q.ux, q.uz, q.nx, q.nz, f.wall->base, 0}, f.wall->len, f.wall->top - f.wall->base, f.name, f.seed); }
  scriptPart(lines, key, out);
  if (!gleam.indices.empty()) { Part g; g.name = "shops:gleam:" + key; g.mat = "lampGlow"; g.pri = 0; g.d = pack(gleam, false); out.parts.push_back(std::move(g)); }
  if (!fascia.indices.empty()) looks.push_back({"shopLm:c", std::move(fascia)});
  long tris = 0;
  for (auto& l : looks) {
    geo::MeshBuilder& mb = l.second;
    if (mb.indices.empty()) continue;
    if (mb.uvs2.size() != mb.vertexCount() * 2) mb.uvs2.assign(mb.vertexCount() * 2, 0.0);  // the tile, for the shader's range cut (its fraction: a shop sign's own number)
    for (size_t i = 0; i < mb.vertexCount(); i++) { mb.uvs2[i * 2] += tx; mb.uvs2[i * 2 + 1] += tz; }
    Part p; p.name = "signs:" + key; p.mat = l.first; p.pri = 0;  // signs.ts renderingGroupId 3
    p.d = pack(mb, false);
    p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3;
    p.mesh = toMesh(p.d, false);  // (no LODs: a simplifier would eat the lettering)
    p.d = PackedMesh();
    tris += (long)mb.indices.size() / 3;
    out.parts.push_back(std::move(p));
  }
  m.nTiles++; m.nBoards += r.c.count; m.nBlades += r.c.projecting; m.nCorners += r.c.plaques; m.nPlates += r.c.named; m.nLetters += letterQuads; m.nTris += tris;
  m.nUnrecorded += r.c.unrecorded; m.nNoRoom += r.c.noRoom;
  if (m.debug)
    std::fprintf(stderr, "[signs] %s: %d boards %d blades %d corner %d plates %ld letters %ld tris (total %ld boards %ld blades %ld corner %ld plates, %ld unrecorded %ld noRoom, %ld tiles)\n",
                 key.c_str(), r.c.count, r.c.projecting, r.c.plaques, r.c.named, letterQuads, tris, m.nBoards.load(), m.nBlades.load(), m.nCorners.load(), m.nPlates.load(),
                 m.nUnrecorded.load(), m.nNoRoom.load(), m.nTiles.load());
}
}  // namespace gp
