// The per-tile coarse ground backing (runtime/godot/src/ground_distant.h) against the ported whole-city distantGround + sinkDistantUnder (city.ts:1358/1323):
// every post of every tile's backing must be at the whole-city backing's height (less the port's own sink), and the tiles together must cover every
// cell of the bake's tile rectangle (a hole in the real ground, the Tuileries tunnel mouth in louvre-mini, shows this backing instead of the sky).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests -Iruntime/godot/src runtime/tests/distant_tile_test.cpp -o runtime/build/distant_tile_test && runtime/build/distant_tile_test louvre-mini
#include "compare.hpp"
#include "city_roads.hpp"
#include "layers_test.hpp"
#include "../godot/src/ground_distant.h"

using namespace geo;

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "louvre-mini";
  lt::Bake B(city);
  City& c = *B.c;
  if (c.pt.heights.empty()) { std::printf("no coarse grid in %s\n", city.c_str()); return 2; }
  std::optional<PackedTerrain> pt = c.pt;
  {  // ground_distant.h farGrid (the far ground past the tiles, ground_far.h) against distantGround over contentBounds(pkg): every post the same, less the sink
    auto boxOf = [](const Json& j) -> std::optional<Box> { if (j.type != Json::Obj) return std::nullopt; return Box{j["x0"].n, j["x1"].n, j["z0"].n, j["z1"].n}; };
    const auto box = contentBounds(boxOf(c.index["box"]), boxOf(c.index["contentBox"]));
    const auto fg = gp::farGrid(c, 1, c.TILE);
    if (!fg || !distantGround(*c.terrain, pt, box)) { std::printf("farGrid: nothing\n"); return 2; }
    long fchk = 0, fbad = 0, fcells = 0;
    for (auto& kv : distantChunks->chunks) {
      const DistantChunk& ch = kv.second;
      for (size_t k = 0; k < ch.id.size(); k++) if (ch.id[k] >= 0) {
        const long pc = (long)(ch.c0 + (double)(k % (size_t)ch.W)), pr = (long)(ch.r0 + std::floor((double)k / ch.W));
        fchk++;
        const bool in = pc >= fg->ca && pc <= fg->ca + fg->nc && pr >= fg->ra && pr <= fg->ra + fg->nr;
        const double got = in ? (double)fg->at(pc, pr) + gp::DISTANT_PORT_SINK : NAN;
        if (!in || std::fabs(got - ch.pos[(size_t)ch.id[k] * 3 + 1]) > 1e-3) { fbad++; if (fbad < 6) std::printf("  FAR MISMATCH post %ld,%ld got %.4f want %.4f\n", pc, pr, got, (double)ch.pos[(size_t)ch.id[k] * 3 + 1]); }
      }
      fcells += (long)ch.idx.size() / 6;
    }
    if (fcells != fg->nc * fg->nr) { fbad++; std::printf("  FAR cells %ld, distantGround %ld\n", fg->nc * fg->nr, fcells); }
    // stride 2 (the mobile tier): the posts land on every tile edge, so no 40 m cell straddles one
    const auto f2 = gp::farGrid(c, 2, c.TILE);
    const double ex = std::fmod(std::fabs(f2->x0), c.TILE), ez = std::fmod(std::fabs(f2->z0), c.TILE);
    if (std::fmod(ex, f2->step) > 1e-6 || std::fmod(ez, f2->step) > 1e-6) { fbad++; std::printf("  FAR stride 2 grid %.0f,%.0f off the tile edges\n", f2->x0, f2->z0); }
    std::printf("far_grid %s: %ld/%ld posts match distantGround over contentBounds, %ld cells %ld mismatch\n", city.c_str(), fchk - fbad, fchk, fcells, fbad);
  }
  if (!distantGround(*c.terrain, pt, std::nullopt)) { std::printf("distantGround: nothing\n"); return 2; }
  std::vector<PackedEdge> all;
  for (const std::string& k : B.order) if (const auto* es = c.edgesIn.find(k)) all.insert(all.end(), es->begin(), es->end());
  sinkDistantUnder(all);
  const PackedTerrain& t = distantChunks->t;
  // (c, r) -> the whole-city backing's height
  std::map<std::pair<long, long>, double> want;
  for (auto& kv : distantChunks->chunks) {
    const DistantChunk& ch = kv.second;
    for (size_t k = 0; k < ch.id.size(); k++) if (ch.id[k] >= 0) want[{(long)(ch.c0 + (double)(k % (size_t)ch.W)), (long)(ch.r0 + std::floor((double)k / ch.W))}] = ch.pos[(size_t)ch.id[k] * 3 + 1];
  }
  long checks = 0, bad = 0, cells = 0;
  size_t sunk = 0;
  for (const std::string& k : B.order) {
    const size_t cm = k.find(',');
    const int tx = std::atoi(k.c_str()), tz = std::atoi(k.c_str() + cm + 1);
    const MeshBuilder m = gp::distantTile(c, tx, tz, B.TILE);  // (the TS backing + the port's sink; the lowering under the drawn ground is checked below)
    cells += (long)m.indices.size() / 6;
    for (size_t v = 0; v < m.vertexCount(); v++) {
      const long pc = std::lround((m.positions[v * 3] - t.x0) / t.step), pr = std::lround((m.positions[v * 3 + 2] - t.z0) / t.step);
      const auto it = want.find({pc, pr});
      checks++;
      const double got = m.positions[v * 3 + 1] + gp::DISTANT_PORT_SINK;
      if (it == want.end() || std::fabs(got - it->second) > 1e-3) { bad++; if (bad < 8) std::printf("  MISMATCH tile %s post %ld,%ld got %.4f want %.4f\n", k.c_str(), pc, pr, got, it == want.end() ? -999.0 : it->second); }
      if (it != want.end() && got < (double)t.heights[(size_t)(pr * (long)t.cols + pc)] - 0.2) sunk++;
    }
  }
  // the port's backing (lowered under the ground the tile draws) must never stand over that ground: every vertex of every road: / facade:brutalist: mesh lies at
  // least the port's sink above the backing triangle under it (the TS draws the backing in a group of its own; here one depth buffer)
  long gv = 0, over = 0; double worst = 0;
  for (const std::string& k : B.order) {
    const size_t cm = k.find(',');
    const int tx = std::atoi(k.c_str()), tz = std::atoi(k.c_str() + cm + 1);
    c.off = {};
    TileBuild T = buildTile(c, k);
    std::vector<const MeshBuilder*> drawn;
    for (const TileMesh& tm : T.meshes) if (!tm.b.indices.empty() && (tm.mat.rfind("road:", 0) == 0 || tm.mat.rfind("facade:brutalist:", 0) == 0)) drawn.push_back(&tm.b);
    const MeshBuilder m = gp::distantTile(c, tx, tz, B.TILE, &drawn);
    std::map<std::pair<long, long>, double> post;
    for (size_t v = 0; v < m.vertexCount(); v++) post[{std::lround((m.positions[v * 3] - t.x0) / t.step), std::lround((m.positions[v * 3 + 2] - t.z0) / t.step)}] = m.positions[v * 3 + 1];
    for (const MeshBuilder* mb : drawn) for (size_t v = 0; v < mb->vertexCount(); v++) {
      const double x = mb->positions[v * 3], yv = mb->positions[v * 3 + 1], z = mb->positions[v * 3 + 2];
      const double fc = (x - t.x0) / t.step, fr = (z - t.z0) / t.step;
      const long pc = (long)std::floor(fc), pr = (long)std::floor(fr);
      const double u = fc - pc, w = fr - pr;
      const auto P = [&](long a, long b) { const auto it = post.find({a, b}); return it == post.end() ? NAN : it->second; };
      const double ya = P(pc, pr), yb = P(pc + 1, pr), ycc = P(pc + 1, pr + 1), yd = P(pc, pr + 1);
      const double yBack = u >= w ? ya + u * (yb - ya) + w * (ycc - yb) : ya + u * (ycc - yd) + w * (yd - ya);
      if (yBack != yBack) continue;  // (a vertex outside the tile's own cells: its neighbour's backing covers it)
      gv++;
      if (yBack > yv - 0.05) { over++; worst = std::max(worst, yBack - yv); if (over < 6) std::printf("  POKE tile %s at %.1f,%.1f ground %.2f backing %.2f\n", k.c_str(), x, z, yv, yBack); }
    }
  }
  std::printf("distant_tile %s: %ld ground vertices checked against the port backing, %ld within 5 cm of it or under it (worst %.2f m)\n", city.c_str(), gv, over, worst);
  bad += over;
  std::printf("distant_tile %s: %ld/%ld posts match the whole-city backing, %ld cells in %zu tiles (%zu posts under a cut) %ld mismatch\n", city.c_str(), checks - bad, checks, cells, B.order.size(), sunk, bad);
  return bad == 0 && checks > 0 && cells > 0 ? 0 : 1;
}
