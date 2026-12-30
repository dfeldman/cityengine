// layers_port.cpp — see layers_port.h. Counterparts: render/quays.ts, bridge-structures.ts, stairs.ts (quays.hpp, bridge_structures.hpp, stairs.hpp), render/tunnels.ts (tunnels.hpp:
// geometry at city load, visibility mirrored below), render/grass-mask.ts + grass-near.ts (grass_mask.hpp, grass_near.hpp; shaders runtime/shaders/grass-near-{shell,card}).
// The quays' lower-quay plantings (trees) go to the tile's TileGround::quayTrees, planted by the veg job. The bridge layer's `covered` (City.coversOutline) and the stairs' `drawnBy` (City.inCover) are: covers.hpp, ground_port.h GroundBuilder::covers.
// tunnels.ts in Godot (one depth buffer, no depth-cleared groups): `hides` is applied in ride_port.cpp's draw loop (layersHides); the ground occluders and the portals' draw order
//   (metadata.first) need nothing (the depth test is the occluder: a hill hides a portal seen from behind, a tube's faces are nearer than the ground over them); the ground's shadow
//   decals are hidden while inside (gp_tun_hide group); the tube and mass are split per tile so they exist wherever the rider is; the SF styles' hand-built portals (sf/tunnels.ts) come from tunnel_portals.hpp.
#include "tune.hpp"
#include "ground_port.h"  // first: city_bridges.hpp (through it) must be parsed before layers.hpp declares geo::Rect
#include "layers_port.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <functional>
#include <set>
#include <atomic>
#include <unordered_map>

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "bridge_structures.hpp"
#include "grass_mask.hpp"
#include "grass_near.hpp"
#include "quays.hpp"
#include "stairs.hpp"
#include "tunnels.hpp"
#include "landmarks/finish.hpp"
#include "tunnel_portals.hpp"

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }

// the grass height lattice of one tile: integer metres, [x0, x0 + nx) x [z0, z0 + nz), the tile's rect plus LAT_MARGIN on every side
TUNE(int, LAT_MARGIN, 4);
struct Lat {
  int x0 = 0, z0 = 0, nx = 0, nz = 0; std::vector<float> h;
  bool has(int x, int z) const { return x >= x0 && x < x0 + nx && z >= z0 && z < z0 + nz; }
  float at(int x, int z) const { return h[(size_t)(z - z0) * nx + (size_t)(x - x0)]; }
};
struct Pend { geo::Rect rect; std::vector<uint8_t> cells; Lat lat; };

// render/tunnels.ts' state, per tunnel, with the ground read from a lattice of 1 m cells along the bore (the terrain itself belongs to the worker)
struct TunVis {
  std::string key;  // "t<lowest bore edge id>": stable while more of the tunnel streams in (part keys and visibility are by it, not by the list index)
  std::vector<geo::XZ> line; std::vector<double> ys, cum; double half = 0, crown = 0;
  std::vector<geo::tunnels::Mouth> mouths;  // p, fx, fz, y only (no meshes)
  std::unordered_map<int64_t, float> ground;  // (x, z) integer metres -> terrain height
  std::set<double> edges;  // tunnels.ts:182 edgeTunnel: the bore edges (hides)
  bool inside = false, tubeEnabled = false;
  struct M { bool portalEnabled = true, shown = false, entryEnabled = false; };
  std::vector<M> m;
  static int64_t cellKey(int x, int z) { return ((int64_t)x << 32) ^ (int64_t)(uint32_t)z; }
  bool groundAt(double x, double z, double& out) const {  // bilinear over the lattice; false where the lattice does not reach
    const int ix = (int)std::floor(x), iz = (int)std::floor(z);
    float v[2][2];
    for (int dz = 0; dz < 2; dz++) for (int dx = 0; dx < 2; dx++) { auto it = ground.find(cellKey(ix + dx, iz + dz)); if (it == ground.end()) return false; v[dz][dx] = it->second; }
    const double fx = x - ix, fz = z - iz;
    out = (v[0][0] * (1 - fx) + v[0][1] * fx) * (1 - fz) + (v[1][0] * (1 - fx) + v[1][1] * fx) * fz;
    return true;
  }
  // tunnels.ts:277 Tunnels::contains (tunnels.hpp), the terrain read from the lattice
  bool contains(double cx, double cy, double cz) const {
    const geo::tunnels::Nearest n = geo::tunnels::nearest(line, cum, {cx, cz});
    if (n.along <= 1.5 || n.along >= cum.back() - 1.5 || n.off > half) return false;
    const double y = geo::tunnels::interp(cum, ys, n.along);
    if (!(cy > y - 1 && cy < y + crown - 0.3)) return false;
    double g = 0;
    if (!groundAt(cx, cz, g)) return false;
    for (int i = 0; i < 8; i++) {
      const double a = i * M_PI / 4;
      double gg = 0;
      if (groundAt(cx + std::cos(a) * geo::tunnels::TUN_GROUND_RING, cz + std::sin(a) * geo::tunnels::TUN_GROUND_RING, gg)) g = std::max(g, gg);
    }
    return !(cy > g + geo::tunnels::TUN_ABOVE_GROUND);
  }
};

// grass-near.ts:187 drawBladeTexture on a native canvas: the ops of grassnear::bladeOps filled with 4x4 supersampling, composited source-over like a 2D canvas (unpremultiplied RGBA8)
Ref<Image> bladeImage(int size = 256) {
  const std::vector<std::string> ops = geo::grassnear::bladeOps(size);
  std::vector<float> R((size_t)size * size, 0.f), A((size_t)size * size, 0.f);  // grey level and alpha (the blades are grey: r = g = b)
  float shade = 0;
  std::vector<std::pair<double, double>> poly;
  double cx = 0, cy = 0;
  auto nums = [](const std::string& s, const char* open) {
    std::vector<double> v; size_t p = s.find(open) + std::strlen(open);
    while (p < s.size() && s[p] != ')') { char* e = nullptr; v.push_back(std::strtod(s.c_str() + p, &e)); p = (size_t)(e - s.c_str()); if (p < s.size() && s[p] == ',') p++; }
    return v;
  };
  for (const std::string& op : ops) {
    if (op.rfind("fillStyle=rgb(", 0) == 0) shade = (float)nums(op, "rgb(")[0] / 255.f;
    else if (op == "beginPath()") poly.clear();
    else if (op.rfind("moveTo(", 0) == 0) { auto v = nums(op, "("); cx = v[0]; cy = v[1]; poly.push_back({cx, cy}); }
    else if (op.rfind("quadraticCurveTo(", 0) == 0) {
      auto v = nums(op, "(");
      const int N = 24;
      for (int i = 1; i <= N; i++) { const double t = (double)i / N, u = 1 - t; poly.push_back({u * u * cx + 2 * u * t * v[0] + t * t * v[2], u * u * cy + 2 * u * t * v[1] + t * t * v[3]}); }
      cx = v[2]; cy = v[3];
    } else if (op == "fill()") {
      std::vector<float> cov((size_t)size * size, 0.f);
      const int SS = 4;
      std::vector<double> xs;
      for (int sr = 0; sr < size * SS; sr++) {
        const double y = (sr + 0.5) / SS; xs.clear();
        for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i, i++) {
          const double ya = poly[j].second, yb = poly[i].second;
          if ((ya > y) == (yb > y)) continue;
          xs.push_back(poly[j].first + (y - ya) / (yb - ya) * (poly[i].first - poly[j].first));
        }
        std::sort(xs.begin(), xs.end());
        const int row = sr / SS;
        for (size_t k = 0; k + 1 < xs.size(); k += 2) {
          const int s0 = std::max(0, (int)std::ceil(xs[k] * SS - 0.5)), s1 = std::min(size * SS - 1, (int)std::floor(xs[k + 1] * SS - 0.5));
          for (int sx = s0; sx <= s1; sx++) cov[(size_t)row * size + (size_t)(sx / SS)] += 1.f / (SS * SS);
        }
      }
      for (size_t i = 0; i < cov.size(); i++) {
        const float sa = std::min(1.f, cov[i]);
        if (sa <= 0) continue;
        const float oa = sa + A[i] * (1 - sa);
        R[i] = (shade * sa + R[i] * A[i] * (1 - sa)) / oa; A[i] = oa;
      }
    }
  }
  PackedByteArray b; b.resize((int64_t)size * size * 4);
  uint8_t* p = b.ptrw();
  for (size_t i = 0; i < R.size(); i++) { const uint8_t g = (uint8_t)std::lround(std::min(1.f, R[i]) * 255.f); p[i * 4] = p[i * 4 + 1] = p[i * 4 + 2] = g; p[i * 4 + 3] = (uint8_t)std::lround(std::min(1.f, A[i]) * 255.f); }
  Ref<Image> im = Image::create_from_data(size, size, false, Image::FORMAT_RGBA8, b);
  im->flip_y();  // Babylon's Texture invertY (default true): the canvas' top row is v = 1; Godot's v = 0 is the first row
  im->generate_mipmaps();
  return im;
}
}  // namespace

// ================================================================================================================================ shared main-thread state
// one mesh as a piece per tile, by the tile of each triangle's centroid; vertices are copied per piece (every attribute at its own stride), triangle order kept
std::vector<std::pair<std::string, geo::MeshBuilder>> splitByTile(const geo::MeshBuilder& b, const std::function<std::string(double, double)>& tileOf) {
  std::vector<std::pair<std::string, geo::MeshBuilder>> out;
  std::map<std::string, size_t> at;
  const size_t nv = b.vertexCount();
  const std::vector<double>* src[5] = {&b.positions, &b.normals, &b.uvs, &b.colors, &b.uvs2};
  size_t stride[5];
  for (int a = 0; a < 5; a++) stride[a] = nv && src[a]->size() % nv == 0 ? src[a]->size() / nv : 0;
  std::vector<std::vector<int64_t>> remap;
  for (size_t i = 0; i + 2 < b.indices.size(); i += 3) {
    double cx = 0, cz = 0;
    for (int k = 0; k < 3; k++) { cx += b.positions[b.indices[i + k] * 3]; cz += b.positions[b.indices[i + k] * 3 + 2]; }
    const std::string tile = tileOf(cx / 3, cz / 3);
    auto it = at.find(tile);
    if (it == at.end()) { it = at.emplace(tile, out.size()).first; out.emplace_back(tile, geo::MeshBuilder()); remap.emplace_back(nv, -1); }
    geo::MeshBuilder& o = out[it->second].second;
    std::vector<int64_t>& rm = remap[it->second];
    for (int k = 0; k < 3; k++) {
      const uint32_t v = b.indices[i + k];
      if (rm[v] < 0) {
        rm[v] = (int64_t)o.vertexCount();
        std::vector<double>* dst[5] = {&o.positions, &o.normals, &o.uvs, &o.colors, &o.uvs2};
        for (int a = 0; a < 5; a++) if (stride[a]) dst[a]->insert(dst[a]->end(), src[a]->begin() + v * stride[a], src[a]->begin() + (v + 1) * stride[a]);
      }
      o.indices.push_back((uint32_t)rm[v]);
    }
  }
  return out;
}

struct LayersShared {
  std::mutex mu;
  double TILE = 200;
  // tunnels (the worker swaps `tun` when a tile brings new bores: under tunMu; the main thread reads it under tunMu)
  std::mutex tunMu;
  std::vector<TunVis> tun;
  std::map<std::string, ObjectID> tunNodes;  // part key -> node
  std::map<std::string, bool> tunWant, tunHas;  // desired / last applied visibility by part key
  // grass (worker -> main hand-over under mu)
  bool grassOn = false;
  std::map<std::string, Pend> pend;
  // grass (main thread only)
  std::unique_ptr<geo::grassmask::GrassMask> mask;
  std::map<std::string, ObjectID> holders;  // tile key -> holder node
  std::map<std::string, Lat> lats;          // tile key -> height lattice
  std::map<std::pair<int, int>, const Lat*> latIdx;  // (tx, tz) -> lats entry: heightAt runs ~4k times per mask recentre, a string key per probe cost ~7 ms a frame
  geo::grassnear::Plan plan;
  geo::grassnear::Quality quality = geo::grassnear::GN::medium;
  bool grassBuilt = false;
  bool autoQ = false;  // game.ts:1178 `big`: the near grass's quality waits for the window (medium past 3.5 MP)
  Ref<ImageTexture> maskTex, heightTex, bladeTex;
  Ref<ShaderMaterial> shellMat, cardMat[2];
  MultiMeshInstance3D* nodes[3] = {nullptr, nullptr, nullptr};
  Ref<Shader> shellShader, cardShader;
  long maskUploads = 0;
  double lastMs = 0;

  double heightAt(double x, double z) const {
    const int ix = (int)std::lround(x), iz = (int)std::lround(z);
    const int tx = (int)std::floor(x / TILE), tz = (int)std::floor(z / TILE);
    auto probe = [&](int ttx, int ttz) -> const Lat* {
      auto it = latIdx.find({ttx, ttz});
      return it != latIdx.end() && it->second->has(ix, iz) ? it->second : nullptr;
    };
    if (const Lat* l = probe(tx, tz)) return l->at(ix, iz);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const Lat* l = probe(tx + dx, tz + dz)) return l->at(ix, iz);
    return 0;
  }

  void buildGrass(Node* anchor);
  void grassFrame(const Vector3& cam, double seconds);
  void tunnelFrame(const Vector3& cam);
};

// ================================================================================================================================ worker
TUNE(bool, TUBES_OPEN, true);   // the whole tube is always drawn, with its traffic. The TS drew 16 m of it fading to black until the camera was inside: its ground hung in the mouth (bore_cut.hpp took that out)
struct LayerBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool lowQuays = false; std::string root;
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }  // the streamed tiles held now (CityData::tileAt)
  std::unique_ptr<geo::tunnels::Tunnels> T;  // game.ts:1765 onTile(tunnels.add(edges)): every bore seen so far
  std::unique_ptr<geo::quays::QuaysLayer> quays; std::unique_ptr<geo::bridges::BridgeStructuresLayer> bridges; std::unique_ptr<geo::stairs::StairsLayer> stairs;
  bool doLayers = true, doTunnels = true, doGrass = true, debug = false;
  struct TunPart { std::string key, tile; geo::MeshBuilder b; bool unlit = false; std::string lamps; std::vector<geo::LampAt> at; };
  std::vector<TunPart> tunParts;
  long nQuays = 0, nBridges = 0, nStairs = 0, nTunnels = 0, grassTiles = 0, ms[4] = {0, 0, 0, 0};

  bool nearOfP(const std::string& key, geo::Near& out) const {  // tiles.ts:356 nearOf over the loaded tiles (a tile that was not loaded is just absent)
    const geo::TileData* own = tileAt(key);
    if (!own) return false;
    const auto [txd, tzd] = geo::keyTile(key);
    const int tx = (int)txd, tz = (int)tzd;
    out = geo::Near(); out.key = key; out.tile = own;
    std::set<double> edges, rails, bridgeIds;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      const geo::TileData* t = tileAt(geo::tileKeyStr(tx + dx, tz + dz));
      if (!t) continue;
      const geo::TileData& d = *t;
      for (const geo::PackedEdge& e : d.edges) if (!edges.count(e.id)) { edges.insert(e.id); out.edges.push_back(&e); }
      for (const geo::PackedRail& r : d.rails) if (!rails.count(r.id)) { rails.insert(r.id); out.rails.push_back(&r); }
      for (const geo::PackedBuilding& b : d.buildings) out.buildings.push_back(&b);
      for (const geo::PackedBridge& b : d.bridges) if (!bridgeIds.count(b.id)) { bridgeIds.insert(b.id); out.bridges.push_back(&b); }
    }
    return true;
  }
  std::string tileOf(double x, double z) const { return geo::tileKeyStr(std::floor(x / TILE), std::floor(z / TILE)); }
};

LayerBuilder::LayerBuilder() {}
LayerBuilder::~LayerBuilder() {}

void LayerBuilder::init(const geo::CityData& cd, geo::City& city, const std::string& root) {
  I.reset(new Impl()); sh = std::make_shared<LayersShared>();
  Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.root = root; m.lowQuays = city.profile->traits.quays; sh->TILE = cd.TILE;
  m.debug = envOn("GP_DEBUG");
  if (envOn("GP_NOLAYERS")) { m.doLayers = m.doTunnels = m.doGrass = false; return; }
  if (envOn("GP_NOQUAYS")) m.doLayers = false;
  if (envOn("GP_NOTUNNELS")) m.doTunnels = false;
  if (envOn("GP_NOGRASS")) m.doGrass = false;
  // game.ts:1176 grassNear: `?grassnear=0|1|2` (here --q.grassNear) wins; Auto is desktop at grass detail 2 only (mobile: none), high
  // unless the canvas passes 3.5 MP (decided in buildGrass, once the window's size is known). GP_GRASSQ=high|medium wins over both.
  const int gnq = gq::cfg().grassNear;
  if (gnq == 0 || (gnq < 0 && gq::cfg().grass < 2)) m.doGrass = false;
  sh->grassOn = m.doGrass;
  if (m.doGrass) {
    const char* gqe = std::getenv("GP_GRASSQ");
    sh->quality = gqe && std::string(gqe) == "high" ? geo::grassnear::GN::high : gqe && std::string(gqe) == "medium" ? geo::grassnear::GN::medium : gnq == 1 ? geo::grassnear::GN::medium : geo::grassnear::GN::high;
    sh->autoQ = !gqe && gnq < 0;
    sh->mask.reset(new geo::grassmask::GrassMask(geo::grassmask::Options{nullptr, nullptr, [s = sh.get()](double x, double z) { return s->heightAt(x, z); }, nullptr}));
  }
  if (m.doLayers) {
    m.quays.reset(new geo::quays::QuaysLayer(*city.terrain, city.water, city.profile->water.riverDrop, city.profile->water.lowerQuays, city.quayWalls)); m.quays->steps = &city.rules.stepWalls;
    m.bridges.reset(new geo::bridges::BridgeStructuresLayer(*city.terrain, city.water, city.profile->water.riverDrop, city.profile->places<geo::places::Bridges>(), [&city](double id) { return city.coversOutline && city.coversOutline(id); }));  // bridge-structures.ts:393 City.coversOutline
    m.stairs.reset(new geo::stairs::StairsLayer()); m.stairs->worn = true;
    m.stairs->terrain = city.terrain.get(); m.stairs->quayWalls = &city.quayWalls;
    m.stairs->special = [](geo::MeshBuilder& out, const std::string& name, const std::vector<double>& line, double width) {  // stairs.ts:167 the named / quay flights, built whole (landmarks_port.cpp)
      lmk::StairOut so;
      lmk::stairway(name, line, width, so);
      const uint32_t base = (uint32_t)out.vertexCount();
      out.positions.insert(out.positions.end(), so.positions.begin(), so.positions.end()); out.normals.insert(out.normals.end(), so.normals.begin(), so.normals.end());
      out.uvs.insert(out.uvs.end(), so.uvs.begin(), so.uvs.end()); out.colors.insert(out.colors.end(), so.colors.begin(), so.colors.end());
      for (uint32_t i : so.indices) out.indices.push_back(i + base);
    };
    m.stairs->drawnBy = [&city](double x, double z) { return city.inCover && city.inCover(x, z); };  // game.ts:1770 City.inCover
    for (const geo::profile::Spot& r : city.profile->ground.rainbowStairs) { const geo::Point q = city.proj->toLocal(r.at); m.stairs->painted.push_back({q.x, q.z, r.radius}); }  // game.ts: Region rainbowStairs (stairs.ts:215)
    const auto& stairs = city.profile->places<geo::places::Stairs>();
  if (city.proj) for (const auto& r : stairs.built) { const geo::Point q = city.proj->toLocal(r.at); m.stairs->built.push_back({q.x, q.z, r.radius}); }
    m.stairs->named = {stairs.byHand.begin(), stairs.byHand.end()};
  }
  if (m.doTunnels) m.T.reset(new geo::tunnels::Tunnels(city.terrain.get(), geo::portals::stylesOf(city.profile->places<geo::places::TunnelStyles>()))); m.T->fit = true;  // game.ts:1764
}

std::vector<std::string> LayerBuilder::addTile(const geo::TileData& td) {
  if (!I || !I->T) return {};
  Impl& m = *I;
  m.T->add(td.edges);  // game.ts:1765
  if (int tx, tz; std::sscanf(td.key.c_str(), "%d,%d", &tx, &tz) == 2 || std::sscanf(td.key.c_str(), "%d_%d", &tx, &tz) == 2) { const double x0 = tx * m.TILE, z0 = tz * m.TILE; m.T->groundCame(x0, z0, x0 + m.TILE, z0 + m.TILE); }
  if (!m.T->dirty) return {};
  // the tunnels changed: their geometry, the camera lattice and the per-tile pieces are made again; the tiles whose pieces changed are returned (to be rebuilt)
  std::map<std::string, std::string> before, after;  // tile -> its pieces' keys and sizes
  for (const Impl::TunPart& tp : m.tunParts) before[tp.tile] += tp.key + ":" + std::to_string(tp.b.indices.size()) + ";";
  {
    const auto t0 = std::chrono::steady_clock::now();
    geo::tunnels::Tunnels& T = *m.T;
    geo::City& city = *m.city;
    std::vector<TunVis> vis;
    std::vector<Impl::TunPart> parts;
    if (!T.bores.empty()) {
      T.update({1e6, 1e4, 1e6});  // builds the geometry (rebuild: tunnels.ts rebuilds every tunnel when bores arrive), the camera far away: nothing inside
      int bad = 0, probes = 0;
      for (size_t ti = 0; ti < T.tunnels.size(); ti++) {
        geo::tunnels::Tunnel& t = T.tunnels[ti];
        TunVis v;
        v.line = t.line; v.ys = t.ys; v.cum = t.cum; v.half = t.section.half; v.crown = t.section.crown; v.edges = t.edges;
        for (const auto& mo : t.mouths) { geo::tunnels::Mouth q; q.p = mo.p; q.fx = mo.fx; q.fz = mo.fz; q.y = mo.y; v.mouths.push_back(q); }
        v.m.resize(v.mouths.size());
        // the ground along the bore (every metre within half + ring + 2 of the line): what contains() reads
        const double pad = t.section.half + geo::tunnels::TUN_GROUND_RING + 2;
        for (size_t i = 1; i < t.line.size(); i++) {
          const geo::XZ &a = t.line[i - 1], &b = t.line[i];
          const double len = std::hypot(b.x - a.x, b.z - a.z);
          for (double s = 0; s <= len + 0.5; s += 0.5) {
            const double px = a.x + (b.x - a.x) * std::min(1.0, s / std::max(len, 1e-9)), pz = a.z + (b.z - a.z) * std::min(1.0, s / std::max(len, 1e-9));
            for (int ix = (int)std::floor(px - pad); ix <= (int)std::ceil(px + pad); ix++) for (int iz = (int)std::floor(pz - pad); iz <= (int)std::ceil(pz + pad); iz++)
              if (std::hypot(ix - px, iz - pz) <= pad + 1.5) { const int64_t k = TunVis::cellKey(ix, iz); if (!v.ground.count(k)) v.ground[k] = (float)city.terrain->heightAt(ix, iz); }
          }
        }
        // check the lattice read against the terrain's: along the bore at a few offsets and heights
        for (double s = 3; s < t.cum.back() - 3; s += 5) {
          const geo::tunnels::Pt p = geo::tunnels::along(t.line, t.cum, s);
          const double y = geo::tunnels::interp(t.cum, t.ys, s);
          for (double off : {0.0, t.section.half * 0.7}) for (double dy : {1.0, 1.7, 4.0}) {
            const double x = p.x + off * 0.7, z = p.z + off * 0.7;
            geo::tunnels::Cam c{x, y + dy, z};
            probes++; if (T.contains(t, c) != v.contains(c.x, c.y, c.z)) bad++;
          }
        }
        // (port) where every corner lies in the tube, for its own light (shaders/tunnel-port.gdshaderinc), and the vault round instead of in flats
        std::string hang; { double oa = -1, ob = -1, lh = 1.3; for (const auto& lp : t.section.lamps) { const double o = std::fabs(lp.o); if (oa < 0) oa = o; ob = o; lh = lp.y; } char w[96]; std::snprintf(w, sizeof w, "%.2f,%.2f,%.2f,%d", std::max(0., oa), std::max(0., ob), lh, t.section.tops.size() > 1 ? 1 : 0); hang = w; double hf = 0; for (const auto& f : t.section.floors) if (f.y == 0) hf = std::max({hf, std::fabs(f.a), std::fabs(f.b)}); std::snprintf(w, sizeof w, ",%.2f", hf); hang += w; }   // the fifth: half the roadway, for its puddles
        std::map<std::string, std::vector<geo::LampAt>> glow; for (double s = 0; s < t.cum.back(); s += 6) for (const auto& lp : t.section.lamps) { const geo::XZ p = geo::tunnels::along(t.line, t.cum, s), q = geo::tunnels::along(t.line, t.cum, std::min(t.cum.back(), s + .5)), r = geo::tunnels::along(t.line, t.cum, std::max(0., s - .5)); const double dx = q.x - r.x, dz = q.z - r.z, l = std::max(1e-6, std::hypot(dx, dz)), o = lp.o * .9; const double x = p.x - dz / l * o, z = p.z + dx / l * o; glow[m.tileOf(x, z)].push_back({(float)x, (float)(geo::tunnels::interp(t.cum, t.ys, s) + lp.y - .1), (float)z, 0, .8f, true}); }   // for what drives and rides in it
        for (geo::MeshBuilder* b : {&t.tube}) { const size_t nv = b->positions.size() / 3; b->uvs.assign(nv * 2, 0); b->uvs2.assign(nv * 2, 0); const double L = t.cum.back(); size_t at = 0;
          for (size_t i = 0; i < nv; i++) { const double x = b->positions[i * 3], z = b->positions[i * 3 + 2]; double best = 1e18, u = 0, o = 0, nx = 0, nz = 0; const size_t n = t.line.size();
            const auto tryAt = [&](size_t k) { const geo::XZ &p = t.line[k - 1], &q = t.line[k]; const double dx = q.x - p.x, dz = q.z - p.z, l2 = dx * dx + dz * dz; if (l2 <= 0) return; const double w = std::clamp(((x - p.x) * dx + (z - p.z) * dz) / l2, 0., 1.), ex = x - p.x - dx * w, ez = z - p.z - dz * w, d = ex * ex + ez * ez; if (d < best) { best = d; at = k; const double l = std::sqrt(l2); u = t.cum[k - 1] + w * l; nx = -dz / l; nz = dx / l; o = ex * nx + ez * nz; } };
            if (at) for (size_t k = at > 1 ? at - 1 : 1; k <= std::min(n - 1, at + 1); k++) tryAt(k); if (best > (t.section.half + 1.5) * (t.section.half + 1.5)) for (size_t k = 1; k < n; k++) tryAt(k);
            const double h = b->positions[i * 3 + 1] - geo::tunnels::interp(t.cum, t.ys, u); b->uvs[i * 2] = u; b->uvs[i * 2 + 1] = std::min(u, L - u); b->uvs2[i * 2] = o; b->uvs2[i * 2 + 1] = h;
            for (const auto& V : t.section.tops) if (o > V.a - .2 && o < V.b + .2 && h > V.spring + .05 && b->normals[i * 3 + 1] < -.02) { const double gx = -(o - V.c) / (V.r * V.r), gy = -(h - V.spring) / (V.rise * V.rise), l = std::hypot(gx, gy); if (l < 1e-9) continue; const double qx = nx * gx / l, qy = gy / l, qz = nz * gx / l; if (qx * b->normals[i * 3] + qy * b->normals[i * 3 + 1] + qz * b->normals[i * 3 + 2] > .75) { b->normals[i * 3] = qx; b->normals[i * 3 + 1] = qy; b->normals[i * 3 + 2] = qz; } } } }
        // the geometry, each piece assigned to the tile it stands in (the tube and the mass: the middle of the bore; a portal and an entry: its mouth)
        double lo = INFINITY; for (double id : t.edges) lo = std::min(lo, id);
        const std::string tk = "t" + geo::jsNumberToString(lo);
        v.key = tk;
        const geo::tunnels::Pt mid = geo::tunnels::along(t.line, t.cum, t.cum.back() / 2);
        auto add = [&](const std::string& key, const std::string& tile, geo::MeshBuilder& b, bool unlit) { if (!b.indices.empty() && (!TUBES_OPEN || key.find(":entry") == std::string::npos)) parts.push_back({key, tile, std::move(b), unlit, unlit ? hang : ""}); };
        // the tube and the mass are one mesh in the TS (tunnels.ts:353); here a piece per tile (by triangle centroid), so the bore stands wherever the rider is, not
        // only while the tile under the bore's middle is loaded (an 850 m Tuileries tunnel): every piece takes the tunnel's one state (tunnelFrame: key before '@')
        for (auto& pc : splitByTile(t.tube, [&](double x, double z) { return m.tileOf(x, z); })) { add(tk + ":tube@" + pc.first, pc.first, pc.second, true); if (!parts.empty()) if (auto g = glow.find(pc.first); g != glow.end()) parts.back().at = std::move(g->second); }
        if (t.mass) for (auto& pc : splitByTile(*t.mass, [&](double x, double z) { return m.tileOf(x, z); })) add(tk + ":mass@" + pc.first, pc.first, pc.second, false);
        (void)mid;
        for (size_t mi = 0; mi < t.mouths.size(); mi++) {
          const std::string mk = tk + ":m" + std::to_string(mi);
          add(mk + ":portal", m.tileOf(t.mouths[mi].p.x, t.mouths[mi].p.z), t.mouths[mi].portal, false);
          add(mk + ":entry", m.tileOf(t.mouths[mi].p.x, t.mouths[mi].p.z), t.mouths[mi].entry, true);
        }
        vis.push_back(std::move(v));
      }
      m.nTunnels = (long)T.tunnels.size();
      if (m.debug) {
        UtilityFunctions::print(String("GPL tunnels=") + String::num_int64((int64_t)T.tunnels.size()) + " parts=" + String::num_int64((int64_t)parts.size()) + " lattice-vs-terrain contains mismatches " + String::num_int64(bad) + "/" + String::num_int64(probes) +
          " ms=" + String::num_int64((int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()));
        for (size_t ti = 0; ti < T.tunnels.size(); ti++) for (const auto& mo : T.tunnels[ti].mouths) UtilityFunctions::print(String("GPL   tunnel ") + String::num_int64((int64_t)ti) + " " + String(T.tunnels[ti].name.c_str()) + " mouth x=" + String::num(mo.p.x, 1) + " y=" + String::num(mo.y, 1) + " z=" + String::num(mo.p.z, 1) + " (Godot z=" + String::num(-mo.p.z, 1) + ") facing " + String::num(mo.fx, 2) + "," + String::num(mo.fz, 2));
      }
    }
    std::vector<Impl::TunPart>().swap(m.tunParts);
    m.tunParts = std::move(parts);
    { std::lock_guard<std::mutex> lk(sh->tunMu); sh->tun = std::move(vis); }
  }
  for (const Impl::TunPart& tp : m.tunParts) after[tp.tile] += tp.key + ":" + std::to_string(tp.b.indices.size()) + ";";
  std::vector<std::string> changed;
  for (auto& kv : before) if (!after.count(kv.first) || after[kv.first] != kv.second) changed.push_back(kv.first);
  for (auto& kv : after) if (!before.count(kv.first)) changed.push_back(kv.first);
  return changed;
}

void LayerBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I) return;
  Impl& m = *I;
  const geo::Rect rect{tx * m.TILE, tz * m.TILE, (tx + 1) * m.TILE, (tz + 1) * m.TILE};
  auto now = [] { return std::chrono::steady_clock::now(); };
  auto since = [&](std::chrono::steady_clock::time_point t0) { return (long)std::chrono::duration_cast<std::chrono::milliseconds>(now() - t0).count(); };
  // ---- quays, bridge structures, stairs: one mesh per material
  if (m.doLayers) {
    const auto t0 = now();
    geo::Near near;
    if (m.nearOfP(key, near)) {
      std::map<std::string, geo::MeshBuilder> byMat;  // "cartoonQuay" | "cartoonLandmark" (stone: bridges + stairs) | "water" (the quay's river seam)
      const auto holeCuts = geo::holecut::cutsIn(m.city->rules.holes, rect.x0, rect.z0, rect.x1, rect.z1);
      auto take = [&](std::vector<geo::TileMesh>&& ms, long& count) {
        for (geo::TileMesh& tm : ms) {
          if (tm.mat == "occluder" || tm.b.indices.empty()) continue;
          geo::holecut::drop(tm.b, holeCuts);   // (no quay of a pond that is a hole now)
          const std::string mat = tm.mat;   // (cartoonBridge: shaders/under.gdshaderinc)
          gp::append(byMat[mat], tm.b, 0); count++;
        }
      };
      std::vector<geo::quays::Planting> trees;
      take(m.quays->build(near, rect, trees), m.nQuays);
      for (const geo::quays::Planting& q : trees) out.quayTrees.insert(out.quayTrees.end(), {q.x, q.z, q.height, q.spin, q.park ? 1.0 : 0.0});  // game.ts:1864 quays.plantWith -> trees.setTrees(`quays:${key}`) (veg_port.h VegShared::tile)
      take(m.bridges->build(near, rect), m.nBridges);
      take(m.stairs->build(near, rect), m.nStairs);
      for (auto& kv : byMat) {
        Part p; p.name = "layer:" + kv.first + ":" + key; p.mat = kv.first; p.pri = kv.first == "water" ? PRI_WATER : 0;
        p.d = pack(kv.second, kv.first != "water");  // water-material reads CUSTOM0 only
        if (m.debug) UtilityFunctions::print(String("GPL ") + String(key.c_str()) + " " + String(kv.first.c_str()) + " tris=" + String::num_int64((int64_t)kv.second.indices.size() / 3) + " box " + gp::bbox(kv.second));
        out.parts.push_back(std::move(p));
      }
    }
    m.ms[0] += since(t0);
  }
  // ---- tunnels: the meshes assigned to this tile
  if (m.doTunnels) for (Impl::TunPart& tp : m.tunParts) {
    if (tp.tile != key) continue;
    Part p; p.name = "tunnel:" + tp.key; p.mat = tp.unlit ? "tunnelUnlit" : "cartoonTunnelFace"; p.special = 1; p.key = tp.key; p.sh = sh; p.tag = tp.lamps;
    p.d = pack(tp.b, true);
    if (!tp.at.empty()) { geo::LampBook& B = geo::lampBook(); std::lock_guard<std::mutex> g(B.mu); B.tiles["tube:" + tp.key] = tp.at; B.version++; }
    out.parts.push_back(std::move(p));
  }
  // ---- the grass mask's raster for this tile and the ground heights under it (worker: the terrain is the worker's)
  if (m.doGrass) {
    const auto t0 = now();
    if (const geo::TileData* tdp = m.tileAt(key)) {
      const geo::TileData& td = *tdp;
      std::vector<uint8_t> cells = geo::grassmask::rasterTile(td.areas, &td.edges, rect, [&] { geo::grassmask::Options o; if (!m.city->dryZones.empty()) o.dry = [&m](double x, double z) { return geo::dryGroundAt(*m.city, x, z); }; return o; }(), td.courts);
      if (!m.city->rules.holes.in(rect.x0, rect.z0, rect.x1, rect.z1).empty()) { const int n = (int)std::lround(m.TILE); for (size_t i = 0; i < cells.size(); i++) if (cells[i] && m.city->rules.holes.open(rect.x0 + (double)(i % n) + 0.5, rect.z0 + (double)(i / n) + 0.5)) cells[i] = 0; }   // no blades over a hole
      if (const char* f = std::getenv("GP_GRASSFORCE")) { const uint8_t t = (uint8_t)std::atoi(f); if (t >= 1 && t <= 4) for (uint8_t& c : cells) if (c) c = t; }  // debug: every lawn cell becomes this type (3 unkempt, 4 meadow: the cards)
      bool any = false; long nz = 0; double gx = 0, gz = 0; const int nn = (int)std::lround(m.TILE);
      for (size_t i = 0; i < cells.size(); i++) if (cells[i]) { any = true; nz++; gx += rect.x0 + (double)(i % nn) + 0.5; gz += rect.z0 + (double)(i / nn) + 0.5; }
      if (m.debug && any) {  // a lawn to stand on: the cell with the most grass in its 17 x 17 neighbourhood, and the type histogram
        long h[5] = {0, 0, 0, 0, 0}; for (uint8_t c : cells) h[std::min<int>(c, 4)]++;
        int best = -1, bi = 0, bj = 0;
        for (int j = 8; j < nn - 8; j += 4) for (int i = 8; i < nn - 8; i += 4) { int c = 0; for (int b = -8; b <= 8; b += 2) for (int a = -8; a <= 8; a += 2) c += cells[(size_t)(j + b) * nn + (size_t)(i + a)] ? 1 : 0; if (c > best) { best = c; bi = i; bj = j; } }
        UtilityFunctions::print(String("GPL ") + String(key.c_str()) + " types 1/2/3/4=" + String::num_int64(h[1]) + "/" + String::num_int64(h[2]) + "/" + String::num_int64(h[3]) + "/" + String::num_int64(h[4]) + " densest 17x17 spot x=" + String::num(rect.x0 + bi, 0) + " z=" + String::num(rect.z0 + bj, 0) + " (Godot z=" + String::num(-(rect.z0 + bj), 0) + ") fill " + String::num_int64(best) + "/81 ground y=" + String::num(m.city->terrain->heightAt(rect.x0 + bi, rect.z0 + bj), 2));
      }
      if (m.debug && any) UtilityFunctions::print(String("GPL ") + String(key.c_str()) + " grass cells=" + String::num_int64(nz) + " centroid x=" + String::num(gx / nz, 0) + " z=" + String::num(gz / nz, 0) + " (Godot z=" + String::num(-gz / nz, 0) + ")");
      if (any) {
        Pend pd; pd.rect = rect; pd.cells = std::move(cells);
        Lat& l = pd.lat; l.x0 = (int)std::floor(rect.x0) - LAT_MARGIN; l.z0 = (int)std::floor(rect.z0) - LAT_MARGIN;
        l.nx = (int)std::ceil(rect.x1 - rect.x0) + 2 * LAT_MARGIN + 1; l.nz = (int)std::ceil(rect.z1 - rect.z0) + 2 * LAT_MARGIN + 1;
        l.h.resize((size_t)l.nx * l.nz);
        for (int j = 0; j < l.nz; j++) for (int i = 0; i < l.nx; i++) l.h[(size_t)j * l.nx + i] = (float)m.city->terrain->grassHeightAt(l.x0 + i, l.z0 + j);
        { std::lock_guard<std::mutex> lk(sh->mu); sh->pend[key] = std::move(pd); }
        Part p; p.name = "grassmask_" + key; p.mat = "grassMask"; p.special = 2; p.key = key; p.sh = sh;
        out.parts.push_back(std::move(p));
        m.grassTiles++;
        if (m.debug) UtilityFunctions::print(String("GPL ") + String(key.c_str()) + " grass mask + heights ms=" + String::num_int64(since(t0)));
      }
    }
    m.ms[2] += since(t0);
  }
  if (m.debug && (m.nQuays || m.nBridges || m.nStairs)) {}  // (counts print with the part list: GP_DEBUG in ground_port.h)
}

// ================================================================================================================================ main thread
Node3D* layersNode(const Part& p, const String& name) {
  Node3D* n = memnew(Node3D);
  n->set_name(name);
  LayersShared& L = *p.sh;
  Pend pd; bool got = false;
  { std::lock_guard<std::mutex> lk(L.mu); auto it = L.pend.find(p.key); if (it != L.pend.end()) { pd = std::move(it->second); L.pend.erase(it); got = true; } }
  if (got && L.mask) {
    { Lat& l = L.lats[p.key]; l = std::move(pd.lat); const auto [kx, kz] = geo::keyTile(p.key); L.latIdx[{(int)kx, (int)kz}] = &l; }
    L.mask->tiles[p.key] = {pd.rect, std::move(pd.cells)};
    L.mask->tiles["~"] = {}; L.mask->release("~");  // GrassMask::build's `stale = true` (private): a release that erases something sets it, so the next near() redraws the window
    L.holders[p.key] = n->get_instance_id();
  }
  return n;
}

void layersRegister(const Part& p, Node* node) {
  LayersShared& L = *p.sh;
  L.tunNodes[p.key] = node->get_instance_id();
  L.tunHas.erase(p.key);  // apply the current state at the next frame
  Node3D* n3 = Object::cast_to<Node3D>(node);
  auto it = L.tunWant.find(p.key.substr(0, p.key.find('@')));
  if (n3 && it != L.tunWant.end()) n3->set_visible(it->second);
  else if (n3 && p.mat == "tunnelUnlit") n3->set_visible(false);  // tubes and entries start hidden (tunnels.ts:353, 369)
}

std::atomic<bool> g_tunnelInside{false};

bool layersCameraInside() { return g_tunnelInside.load(); }

// tunnels.ts:188 hides: an edge in a tunnel the camera is not in (cars and walkers on it are not drawn: game.ts:4155, :4167)
bool layersHides(const LayersShared& L, double edgeId) {
  std::lock_guard<std::mutex> lk(const_cast<LayersShared&>(L).tunMu);
  if (TUBES_OPEN) return false;   // (seen through the open mouth)
  for (const TunVis& t : L.tun) if (t.edges.count(edgeId)) return !t.inside;
  return false;
}

void LayersShared::tunnelFrame(const Vector3& cam) {
  std::lock_guard<std::mutex> tl(tunMu);
  for (size_t ti = 0; ti < tun.size(); ti++) {
    TunVis& t = tun[ti];
    const std::string& tk = t.key;
    // tunnels.ts:220 update(), the camera in the TS frame
    const bool inside = t.contains(cam.x, cam.y, cam.z);
    if (envOn("GP_TUNDBG")) {  // debug: where the eye stands against each bore (once a second at 60 fps)
      static int dn = 0;
      if (dn++ % 60 == 0) { const geo::tunnels::Nearest nn = geo::tunnels::nearest(t.line, t.cum, {cam.x, cam.z}); double g = -999; t.groundAt(cam.x, cam.z, g);
        UtilityFunctions::print(String("GPL tunnel ") + String::num_int64((int64_t)ti) + " eye " + String::num(cam.x, 1) + "," + String::num(cam.y, 1) + "," + String::num(cam.z, 1) + " along " + String::num(nn.along, 1) + " off " + String::num(nn.off, 1) + " half " + String::num(t.half, 1) + " ground " + String::num(g, 2) + " inside " + (inside ? "1" : "0") + " nodes " + String::num_int64((int64_t)tunNodes.size())); } }
    if (inside != t.inside) { t.inside = inside; t.tubeEnabled = inside; }
    tunWant[tk + ":tube"] = t.tubeEnabled || TUBES_OPEN; tunWant[tk + ":mass"] = true;
    for (size_t mi = 0; mi < t.mouths.size(); mi++) {
      const geo::tunnels::Mouth& mo = t.mouths[mi];
      TunVis::M& q = t.m[mi];
      q.portalEnabled = std::hypot(cam.x - mo.p.x, cam.z - mo.p.z) < geo::tunnels::PORTAL_SEEN;
      const bool show = !inside && geo::tunnels::Tunnels::inFront(mo, t.half, {cam.x, cam.y, cam.z});
      if (show != q.shown) { q.shown = show; q.entryEnabled = show; }
      const std::string mk = tk + ":m" + std::to_string(mi);
      tunWant[mk + ":portal"] = q.portalEnabled; tunWant[mk + ":entry"] = q.entryEnabled && !TUBES_OPEN;
    }
  }
  // tunnels.ts:253 occluders(inside): the ground-occluder meshes have no counterpart here (one depth buffer: the ground over a bore is a one-sided top face, culled from under it,
  // and the tube's own faces are nearer than anything above), but the ground's SHADOW decals and the soft path overlay, draped over a mouth, follow the cut down through the
  // tube's inside (tunnels.ts:265): hidden while the camera is in a bore (nodes in the group `gp_tun_hide`, ground_port.h makeNode; ones that stream in while inside start hidden)
  bool anyInside = false;
  for (const TunVis& t : tun) if (t.inside) { anyInside = true; break; }
  if (anyInside != g_tunnelInside.load()) {
    g_tunnelInside.store(anyInside);
    if (SceneTree* st = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop())) st->call_group("gp_tun_hide", "set_visible", !anyInside);
  }
  for (auto it = tunNodes.begin(); it != tunNodes.end();) {
    if (!UtilityFunctions::is_instance_id_valid(it->second)) { tunHas.erase(it->first); it = tunNodes.erase(it); continue; }
    const std::string base = it->first.substr(0, it->first.find('@'));
    const bool want = tunWant.count(base) ? tunWant[base] : false;
    auto h = tunHas.find(it->first);
    if (h == tunHas.end() || h->second != want) {
      Object* o = UtilityFunctions::instance_from_id(it->second);
      if (Node3D* n = Object::cast_to<Node3D>(o)) n->set_visible(want);
      tunHas[it->first] = want;
    }
    ++it;
  }
}

void LayersShared::buildGrass(Node* anchor) {
  using namespace geo::grassnear;
  if (autoQ) {  // game.ts:1178 big = engine render width x height > 3.5e6 (the 3D viewport: the window x scale3d)
    const Window* w = anchor->get_tree() ? anchor->get_tree()->get_root() : nullptr;
    const double sc = gq::cfg().scale3d > 0 ? gq::cfg().scale3d : 1.0;
    if (w && (double)w->get_size().x * w->get_size().y * sc * sc > 3.5e6) quality = geo::grassnear::GN::medium;
  }
  plan = geo::grassnear::plan(quality);
  Ref<Image> mi = Image::create_empty(geo::grassmask::GM::window, geo::grassmask::GM::window, false, Image::FORMAT_R8);
  maskTex = ImageTexture::create_from_image(mi);
  Ref<Image> hi = Image::create_empty(geo::grassmask::GM::heightCells, geo::grassmask::GM::heightCells, false, Image::FORMAT_RF);
  heightTex = ImageTexture::create_from_image(hi);
  bladeTex = ImageTexture::create_from_image(bladeImage());
  ResourceLoader* rl = ResourceLoader::get_singleton();
  shellShader = rl->load("res://shaders/port/grass-near-shell.gdshader");
  cardShader = rl->load("res://shaders/port/grass-near-card.gdshader");
  auto base = [&](const Ref<ShaderMaterial>& mt) { mt->set_shader_parameter("uMask", maskTex); mt->set_shader_parameter("uHeight", heightTex); mt->set_shader_parameter("uBaseY", 0.0f); };
  auto v4 = [](const V4& a) { return Vector4((float)a[0], (float)a[1], (float)a[2], (float)a[3]); };
  // an instanced mesh: positions (+ uvs), the 16-float TS matrices become Godot's (transform 12 | custom 4): the matrix's first four floats ride as INSTANCE_CUSTOM
  auto make = [&](const geo::grassnear::Mesh& g, bool uv, const Ref<ShaderMaterial>& mat, const char* name) -> MultiMeshInstance3D* {
    PackedVector3Array P; PackedVector2Array U; PackedInt32Array I;
    const int64_t n = (int64_t)g.positions.size() / 3;
    P.resize(n); for (int64_t i = 0; i < n; i++) P[i] = Vector3((float)g.positions[i * 3], (float)g.positions[i * 3 + 1], (float)g.positions[i * 3 + 2]);
    if (uv) { U.resize(n); for (int64_t i = 0; i < n; i++) U[i] = Vector2((float)g.uvs[i * 2], (float)g.uvs[i * 2 + 1]); }
    I.resize((int64_t)g.indices.size()); for (size_t i = 0; i < g.indices.size(); i++) I[(int64_t)i] = (int32_t)g.indices[i];
    Array arr; arr.resize(godot::Mesh::ARRAY_MAX);
    arr[godot::Mesh::ARRAY_VERTEX] = P; if (uv) arr[godot::Mesh::ARRAY_TEX_UV] = U; arr[godot::Mesh::ARRAY_INDEX] = I;
    Ref<ArrayMesh> am; am.instantiate(); am->add_surface_from_arrays(godot::Mesh::PRIMITIVE_TRIANGLES, arr);
    am->surface_set_material(0, mat);
    const int64_t cnt = (int64_t)g.instances.size() / g.matrixStride;
    Ref<MultiMesh> mm; mm.instantiate();
    mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_custom_data(true); mm->set_mesh(am); mm->set_instance_count((int32_t)cnt);
    PackedFloat32Array buf; buf.resize(cnt * 16);
    float* b = buf.ptrw();
    for (int64_t i = 0; i < cnt; i++) {
      float* d = b + i * 16; const float* s = g.instances.data() + i * g.matrixStride;
      d[0] = 1; d[1] = 0; d[2] = 0; d[3] = 0; d[4] = 0; d[5] = 1; d[6] = 0; d[7] = 0; d[8] = 0; d[9] = 0; d[10] = 1; d[11] = 0;  // identity (3 rows of basis | origin)
      d[12] = s[0]; d[13] = s[1]; d[14] = s[2]; d[15] = s[3];                                                                      // INSTANCE_CUSTOM = world0
    }
    mm->set_buffer(buf);
    MultiMeshInstance3D* node = memnew(MultiMeshInstance3D);
    node->set_name(name); node->set_multimesh(mm);
    node->set_custom_aabb(AABB(Vector3(-1e5f, -1e5f, -1e5f), Vector3(2e5f, 2e5f, 2e5f)));  // positions come from uCam in the shader: never cull
    node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    return node;
  };
  shellMat.instantiate(); shellMat->set_shader(shellShader); base(shellMat);
  shellMat->set_shader_parameter("uShell", v4(plan.uShell)); shellMat->set_shader_parameter("uShH", v4(plan.uShH)); shellMat->set_shader_parameter("uShCell", v4(plan.uShCell)); shellMat->set_shader_parameter("uStraw", v4(plan.uStraw));
  // (the shells are gone: shaders/lawn.gdshaderinc walks the eye's ray through blades on the lawn itself, nodes[0] stays empty)
  for (size_t i = 0; i < plan.cards.size() && i < 2; i++) {
    const CardLayer& c = plan.cards[i];
    cardMat[i].instantiate(); cardMat[i]->set_shader(cardShader); base(cardMat[i]);
    cardMat[i]->set_shader_parameter("uTex", bladeTex);
    cardMat[i]->set_shader_parameter("uLayer", v4(V4{c.layer[0], c.layer[1], c.layer[2], c.layer[3]}));
    cardMat[i]->set_shader_parameter("uInOut", Vector2((float)c.inOut[0], (float)c.inOut[1]));
    cardMat[i]->set_shader_parameter("uCH", v4(c.uCH)); cardMat[i]->set_shader_parameter("uCW", v4(c.uCW)); cardMat[i]->set_shader_parameter("uCWind", v4(c.uCWind)); cardMat[i]->set_shader_parameter("uCStraw", v4(c.uCStraw));
    cardMat[i]->set_shader_parameter("uK0", v4(c.uK0)); cardMat[i]->set_shader_parameter("uK1", v4(c.uK1)); cardMat[i]->set_shader_parameter("uK2", v4(c.uK2));
    nodes[1 + i] = make(c.mesh, true, cardMat[i], i ? "grassCardsB" : "grassCardsA");
  }
  for (MultiMeshInstance3D* n : nodes) if (n) anchor->add_child(n);
  grassBuilt = true;
}

void LayersShared::grassFrame(const Vector3& cam, double seconds) {
  if (!grassOn || !mask) return;
  // tiles that went away (their holder node was freed with the tile root)
  for (auto it = holders.begin(); it != holders.end();) {
    if (!UtilityFunctions::is_instance_id_valid(it->second)) { mask->release(it->first); { const auto [kx, kz] = geo::keyTile(it->first); latIdx.erase({(int)kx, (int)kz}); } lats.erase(it->first); it = holders.erase(it); } else ++it;
  }
  if (holders.empty() && !grassBuilt) return;
  if (!grassBuilt) {
    Node3D* h = Object::cast_to<Node3D>(UtilityFunctions::instance_from_id(holders.begin()->second));
    if (!h || !h->is_inside_tree()) return;
    buildGrass(h->get_tree()->get_root());
  }
  using namespace geo::grassmask;
  static int dbgN = 0;
  if (envOn("GP_DEBUG") && dbgN++ < 3) UtilityFunctions::print(String("GPL grassFrame cam ") + String::num(cam.x, 1) + "," + String::num(cam.y, 1) + "," + String::num(cam.z, 1) + " holders=" + String::num_int64((int64_t)holders.size()) + " tiles=" + String::num_int64((int64_t)mask->tiles.size()) + " uploads=" + String::num_int64(maskUploads));
  const auto gn0 = std::chrono::steady_clock::now();
  const bool moved = mask->near(cam.x, cam.z);
  const auto gn1 = std::chrono::steady_clock::now();
  if (moved) {  // the rider moved 8 m or a tile arrived: the window and the ground under it
    PackedByteArray b; b.resize((int64_t)mask->bytes.size()); std::memcpy(b.ptrw(), mask->bytes.data(), mask->bytes.size());
    maskTex->update(Image::create_from_data(GM::window, GM::window, false, Image::FORMAT_R8, b));
    PackedByteArray hb; hb.resize((int64_t)mask->heights.size() * 4); std::memcpy(hb.ptrw(), mask->heights.data(), mask->heights.size() * 4);
    heightTex->update(Image::create_from_data(GM::heightCells, GM::heightCells, false, Image::FORMAT_RF, hb));
    maskUploads++;
    if (geo::profOn()) std::fprintf(stderr, "GP_PROFILE grass near=%.1f upload=%.1f ms\n", std::chrono::duration<double, std::milli>(gn1 - gn0).count(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - gn1).count());
  }
  // grass-near.ts:400 update(): light, camera, mask origin, clock (the TS frame: the sun is the direction TO the sun, DAYLIGHT.sun negated)
  const Vector3 o(mask->origin.x, mask->origin.z, mask->origin.size), cm(cam.x, 0, cam.z);
  auto set = [&](const Ref<ShaderMaterial>& m) {
    if (m.is_null()) return;
    // game.ts:1201 near.setLight(DAYLIGHT.sun.negate(), { sky, sunCol, fog, fogD, expo: 1 })
    const geo::daylight::State& L = lk::state();
    m->set_shader_parameter("uSky", lk::v3(L.d.skyColour)); m->set_shader_parameter("uSunCol", lk::v3(L.d.sunColour)); m->set_shader_parameter("uSunDir", -lk::v3(L.d.sun));
    m->set_shader_parameter("uFog", lk::v3(L.d.fogColour)); m->set_shader_parameter("uFogD", (float)L.d.fogDensity); m->set_shader_parameter("uExpo", 1.0f);
    m->set_shader_parameter("uCam", cm); m->set_shader_parameter("uMaskO", o);
  };
  set(shellMat); set(cardMat[0]); set(cardMat[1]);
  for (int i = 0; i < 2; i++) if (cardMat[i].is_valid()) cardMat[i]->set_shader_parameter("uTime", (float)seconds);
}

void layersFrame(LayersShared& L, const Vector3& camTS, double seconds) {
  L.tunnelFrame(camTS);  // (locks tunMu; nothing to do while no bore has streamed in)
  L.grassFrame(camTS, seconds);
}

}  // namespace gp
