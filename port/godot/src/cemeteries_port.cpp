// cemeteries_port.cpp — see cemeteries_port.h. Counterparts: render/cemeteries.ts (geo/cemeteries.hpp), render/overhead.ts (geo/overhead.hpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "cemeteries_port.h"
#include "quality.h"
#include "../../geo/cemeteries.hpp"
#include "../../geo/overhead.hpp"
#include "../../geo/street_rails.hpp"

#include <chrono>
#include <cstdlib>
#include <mutex>

namespace gp {
using namespace godot;
namespace cm = geo::cemeteries;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
std::string readAll(const std::string& p) { try { return geo::cityReadFile(p); } catch (...) { return ""; } }
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
struct Cem {
  cm::Spec spec;
  double x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::once_flag once;
  cm::Layout L;
  std::map<std::pair<int, int>, std::vector<uint32_t>> byTile;  // the tile (floor(x / TILE), floor(z / TILE)) each part stands in
};

struct CemeteriesBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = false, debug = false;
  double range = 0;
  std::unique_ptr<geo::Projection> proj;
  std::vector<std::unique_ptr<Cem>> cems;
  Ref<ArrayMesh> proto[cm::N_PROTOS];
  std::atomic<long> nLaid{0}, nParts{0}, nInst{0}, nTiles{0};
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }

  void layout(Cem& c) {
    std::call_once(c.once, [&]() {
      const double t0 = nowMs();
      // the ways of the tiles round the whole outline, whether or not the ride has them resident (the streaming drops far tiles' data: a cemetery wider than the data ring would
      // lose its alleys and clearances on the far side for good): a tile that is not loaded is read from disk, its edges only, for the length of this layout
      std::map<std::string, std::unique_ptr<geo::TileData>> disk;
      const geo::MapIndexLite idx{cd->index["zFloor"].n, cd->index["tile"].n, cd->index["dict"]};
      const cm::World w = cm::worldFor(c.spec, *proj, TILE, [&](const std::string& k) -> const geo::TileData* {
        if (const geo::TileData* t = tileAt(k)) return t;
        auto it = disk.find(k);
        if (it != disk.end()) return it->second.get();
        const size_t cc = k.find(',');
        const std::string f = cd->root + "/public/cities/" + cd->city + "/v3/" + k.substr(0, cc) + "_" + k.substr(cc + 1) + ".json";
        std::string txt; if (!geo::readTileText(f, txt)) txt.clear();  // (plain or .json.gz)
        std::unique_ptr<geo::TileData> td;
        if (!txt.empty()) { try { td.reset(new geo::TileData(geo::adaptTile(geo::Json::parse(txt), idx))); } catch (...) {} }
        return (disk[k] = std::move(td)).get();
      });
      c.L = cm::layout(c.spec, *proj, w, cd->profile->places<geo::places::Cemeteries>());
      for (size_t i = 0; i < c.L.placed.size(); i++) {
        const cm::Placed& p = c.L.placed[i];
        c.byTile[{(int)std::floor(p.x / TILE), (int)std::floor(p.z / TILE)}].push_back((uint32_t)i);
      }
      nLaid++; nParts += (long)c.L.placed.size();
      std::fprintf(stderr, "[cemeteries] %s (%s): %zu parts, %zu clearance segments, %zu ways, %.0f ms\n", c.spec.name.c_str(), c.spec.style.c_str(), c.L.placed.size(), c.L.segs.size(), w.ways.size(), nowMs() - t0);
    });
  }
};

CemeteriesBuilder::CemeteriesBuilder() {}
CemeteriesBuilder::~CemeteriesBuilder() {}
long CemeteriesBuilder::builtCemeteries() const { return I ? I->nLaid.load() : 0; }
long CemeteriesBuilder::layoutParts() const { return I ? I->nParts.load() : 0; }
long CemeteriesBuilder::builtInstances() const { return I ? I->nInst.load() : 0; }

void CemeteriesBuilder::init(const geo::CityData& cd, geo::City& city, const std::string&) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG") || envOn("GP_CEMDEBUG");
  m.on = gq::cfg().cemeteries && !envOn("GP_NOCEMETERIES") && !envOn("GP_NOEXTRAS");
  m.range = gq::cfg().cemeteryRange;
  if (!m.on) return;
  // game.ts:1553 cemeteryManifest(base, [city, region]): the first name that has a file
  std::string txt;
  for (const std::string& n : {cd.city, cd.profile->id}) {
    if (n.empty()) continue;
    const std::string t = readAll(cd.root + "/public/landmarks/" + n + "-cemeteries.json");
    size_t i = 0; while (i < t.size() && std::isspace((unsigned char)t[i])) i++;
    if (i < t.size() && t[i] == '[') { txt = t; break; }
  }
  if (txt.empty()) { m.on = false; return; }
  m.proj.reset(new geo::Projection(geo::LatLon{cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}));
  for (cm::Spec& s : cm::readSpecs(geo::Json::parse(txt))) {
    std::unique_ptr<Cem> c(new Cem());
    c->spec = std::move(s);
    cm::outlineBox(c->spec, *m.proj, c->x0, c->x1, c->z0, c->z1);
    m.cems.push_back(std::move(c));
  }
  for (int p = 0; p < cm::N_PROTOS; p++) m.proto[p] = toMesh(pack(cm::proto(p), true), false);
  std::fprintf(stderr, "[cemeteries] %zu cemeteries in the manifest, laid out on first use per cemetery (range %.0f m)\n", m.cems.size(), m.range);
}

void CemeteriesBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  const double rx0 = tx * m.TILE, rz0 = tz * m.TILE, rx1 = (tx + 1) * m.TILE, rz1 = (tz + 1) * m.TILE;
  std::vector<std::pair<const cm::Placed*, int>> mine[cm::N_PROTOS];
  int cems = 0;
  for (auto& cp : m.cems) {
    Cem& c = *cp;
    if (c.x1 < rx0 || c.x0 >= rx1 || c.z1 < rz0 || c.z0 >= rz1) continue;
    m.layout(c);
    auto it = c.byTile.find({tx, tz});
    if (it == c.byTile.end()) continue;
    cems++;
    for (uint32_t i : it->second) mine[c.L.placed[i].p].emplace_back(&c.L.placed[i], 0);
  }
  if (!cems) return;
  geo::Terrain& terrain = *m.city->terrain;
  long total = 0;
  for (int p = 0; p < cm::N_PROTOS; p++) {
    const auto& v = mine[p];
    if (v.empty()) continue;
    Part pt; pt.name = std::string("cemetery:") + cm::protoName(p) + ":" + key; pt.mat = "cartoonInst"; pt.tag = "solid"; pt.pri = 0;  // cemeteries.ts:530 renderingGroupId 3, cartoonMaterial (instanced)
    pt.mesh = m.proto[p];
    pt.nv = m.proto[p]->surface_get_array_len(0);
    pt.nt = m.proto[p]->surface_get_array_index_len(0) / 3;
    pt.ninst = (int64_t)v.size();
    pt.mm.instantiate(); pt.mm->set_transform_format(MultiMesh::TRANSFORM_3D); pt.mm->set_use_colors(false); pt.mm->set_use_custom_data(true);
    pt.mm->set_mesh(pt.mesh); pt.mm->set_instance_count((int32_t)v.size());
    for (size_t i = 0; i < v.size(); i++) {
      const cm::Placed& q = *v[i].first;
      const double y = terrain.heightAt(q.x, q.z) - cm::GROUND_SINK;  // place(): the ground under the part's own centre
      const double c = std::cos(q.h), s = std::sin(q.h);
      // Babylon RotY(h) in the TS frame: local +x -> (cos h, 0, -sin h), local +z (the plot's face) -> (sin h, 0, cos h); Scale first
      const Basis b(Vector3((float)(c * q.sx), 0, (float)(-s * q.sx)), Vector3(0, (float)q.sy, 0), Vector3((float)(s * q.sz), 0, (float)(c * q.sz)));
      pt.mm->set_instance_transform((int32_t)i, Transform3D(b, Vector3((float)q.x, (float)y, (float)q.z)));
      pt.mm->set_instance_custom_data((int32_t)i, Color((float)q.c[0], (float)q.c[1], (float)q.c[2], 1.0f + (float)p));   // over 1: which kind of stone it is (shaders/cartoon-material.gdshaderinc tombLook)
    }
    total += (long)v.size();
    out.parts.push_back(std::move(pt));
  }
  m.nInst += total; m.nTiles++;
  if (m.debug) std::fprintf(stderr, "[cemeteries] %s: %d cemeteries, %ld instances (total %ld instances, %ld tiles)\n", key.c_str(), cems, total, m.nInst.load(), m.nTiles.load());
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
struct OverheadBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = true, rails = true, debug = false;
  std::atomic<long> nTrack{0}, nTiles{0}, nRails{0}, nTris{0};
};
OverheadBuilder::OverheadBuilder() {}
OverheadBuilder::~OverheadBuilder() {}
long OverheadBuilder::builtRails() const { return I ? I->nRails.load() : 0; }
long OverheadBuilder::builtTris() const { return I ? I->nTris.load() : 0; }

void OverheadBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG") || envOn("GP_OVERDEBUG");
  m.rails = !envOn("GP_NORAILS"); m.on = gq::cfg().overhead && !envOn("GP_NOOVERHEAD") && !envOn("GP_NOEXTRAS");
}

void OverheadBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->cd) return;
  Impl& m = *I;
  const geo::TileData* own = m.cd->tileAt(key);
  if (!own || own->rails.empty()) return;
  geo::Terrain& terrain = *m.city->terrain;
  if (m.rails) {   // the track itself (street-rails.ts): under a street's corridor a Paris main line stays on its bed
    geo::MeshBuilder t; const bool paris = m.cd->profile->traits.quays; const double x0 = tx * m.TILE, z0 = tz * m.TILE;
    geo::streetrails::streetRails(t, own->rails, [&terrain](double x, double z) { return terrain.heightAt(x, z); }, [&terrain, paris](double x, double z) { const double h = terrain.heightAt(x, z); if (!paris) return h; const double raw = terrain.rawHeightAt(x, z); return h - raw > 1.5 ? raw : h; }, [&](double x, double z) { return x >= x0 && x < x0 + m.TILE && z >= z0 && z < z0 + m.TILE; });
    if (!t.indices.empty()) { Part p; p.name = "streetRails:" + key; p.mat = "cartoonStatic"; p.tag = "solid"; p.pri = 0; p.d = pack(t, true); out.parts.push_back(std::move(p)); m.nTrack += (long)t.indices.size() / 3; if (m.debug) std::fprintf(stderr, "[rails] %s: %zu lines %zu tris\n", key.c_str(), own->rails.size(), t.indices.size() / 3); }
  }
  if (!m.on) return;
  const std::function<double(double, double)> ground = [&terrain](double x, double z) { return terrain.heightAt(x, z); };
  // game.ts:1774 blocked = city.furnitureNear(x, z, 1.6): the 3x3 tiles' point furniture (the signals have their own grid)
  const std::function<bool(double, double)> blocked = [&](double x, double z) {
    const int bx = (int)std::floor(x / m.TILE), bz = (int)std::floor(z / m.TILE);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      const geo::TileData* t = m.cd->tileAt(geo::tileKeyStr(bx + dx, bz + dz));
      if (t) for (const geo::PackedFurniture& f : t->furniture) if (f.kind != "signals" && geo::jsHypot({f.x - x, f.z - z}) < 1.6) return true;
    }
    return false;
  };
  const auto rails = geo::overhead::overheadRails(own->rails, true, tx, tz, m.TILE, ground, blocked);
  if (rails.empty()) return;
  geo::MeshBuilder all, strips;
  for (const auto& r : rails) { if (!r.mesh.indices.empty()) append(all, r.mesh, 0); if (!r.wire.indices.empty()) append(strips, r.wire, 0); }
  if (!strips.indices.empty()) { Part p; p.name = "wires:tram:" + key; p.mat = "wires"; p.pri = 0; p.d = pack(strips, true); out.parts.push_back(std::move(p)); }
  if (all.indices.empty()) return;
  Part p; p.name = "overhead:" + key; p.mat = "cartoonStatic"; p.tag = "solid"; p.pri = 0;  // overhead.ts:97 renderingGroupId 3, cartoonMaterial 'cartoonOverhead' (static)
  p.d = pack(all, true);
  out.parts.push_back(std::move(p));
  m.nTiles++; m.nRails += (long)rails.size(); m.nTris += (long)all.indices.size() / 3;
  if (m.debug || m.nTiles <= 3 || m.nTiles % 25 == 0) std::fprintf(stderr, "[overhead] %s: %zu rails %zu tris (total %ld rails, %ld tiles)\n", key.c_str(), rails.size(), all.indices.size() / 3, m.nRails.load(), m.nTiles.load());
}
}  // namespace gp
