// holds_test — geo/avatarkit/holds.hpp: addLoungeClips and beachSpec against port/golden/out/holds.json (golden/holds.ts); handleHold and skateStance (not exported by the TS) held to what they
// promise on the crowd's own bodies: the wrists at the pram's handle, the ankles over the trucks at the deck's height, bones neither stretched nor turned inside out; the pram's mesh sound.
#include <cstdio>
#include <fstream>
#include <sstream>
#include "avatarkit/crowd_baked.hpp"
#include "avatarkit/holds.hpp"
using namespace geo; using namespace geo::avatarkit;
static long checks = 0, bad = 0;
static void ok(bool c, const std::string& w) { checks++; if (!c && ++bad <= 20) std::printf("  FAIL %s\n", w.c_str()); }
int main() {
  std::ifstream f("port/golden/out/holds.json"); if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::stringstream ss; ss << f.rdbuf(); const Json G = Json::parse(ss.str());
  ClipSet set = loadClips(); addLoungeClips(set);
  for (const Json& c : G["clips"].a) {
    const Clip* m = set.find(c["name"].s); ok(m && m->frames == (int)c["frames"].n, c["name"].s + " frames"); if (!m) continue;
    const size_t N = set.bones.size() * 4; double w = 0; size_t k = 0;
    for (const Json& at : c["at"].a) { for (size_t i = 0; i < N; i++, k++) w = std::max(w, std::fabs(m->rot[(size_t)at.n * N + i] - c["rot"].a[k].n)); for (size_t i = 0; i < 3; i++) w = std::max(w, std::fabs(m->hips[(size_t)at.n * 3 + i] - c["hips"].a[k / N * 3 - 3 + i].n)); }
    ok(w < 1e-12, c["name"].s + " worst " + std::to_string(w));
  }
  for (const Json& s : G["specs"].a) { Json want = s["spec"]; const std::string a = specToJson(beachSpec(s["seed"].n)).dump(), b = specToJson(normalizeSpec(&want)).dump(); ok(a == b, "beachSpec " + std::to_string((long)s["seed"].n) + "\n   " + a.substr(0, 300) + "\n   " + b.substr(0, 300)); }
  wardrobeFor("paris");
  for (int i = 0; i < 4; i++) {
    const double seed = (double)(int32_t)(0xa54ff53au ^ (uint32_t)((uint64_t)(i + 1) * 0x9e3779b9ull)); const AvatarGeometry g = buildAvatarGeometry(cityClothes(randomSpec(seed), seed, 4 + i), Quality::Low); const std::string id = " body " + std::to_string(i);
    { AvatarRig av(g.rig); HandleHold h; double worst = 0; int n = 0;
      bakeStride(av, CrowdGait::Walk, [&](AvatarRig& a, int fr) { if (fr < 0) { h.start(a); return; } h.apply(a); const PosedNodes p(a); for (const Limb& l : h.arms) { const double sd = p.at[(size_t)l.end].x > 0 ? 1 : -1; worst = std::max(worst, p.at[(size_t)l.end].subtract(Vector3(sd * PRAM_HANDS / 2, h.handle.y + PRAM_WRIST_UP, h.handle.z - PRAM_WRIST_BACK)).length()); } n++; });
      ok(n == FRAMES + 1 && worst < 0.03, "hands off the handle by " + std::to_string(worst) + id);
      const bmesh::PramMeshes pm = bmesh::buildPram(h.handle.y + 0.155, h.handle.z); for (const bmesh::MeshData* d : {&pm.body, &pm.dark}) { double e = 0; for (size_t k = 0; k < d->nor.v.size(); k += 3) e = std::max(e, std::fabs(std::sqrt(d->nor.v[k] * d->nor.v[k] + d->nor.v[k + 1] * d->nor.v[k + 1] + d->nor.v[k + 2] * d->nor.v[k + 2]) - 1)); ok(!d->idx.empty() && e < 1e-5, "pram normals" + id); } }
    { AvatarRig av(g.rig); SkateStance s; double worst = 0;
      bakeClipLoop(av, set, "Idle_Loop", FRAMES, nullptr, 4, false, [&](AvatarRig& a, int fr) { if (fr < 0) { s.start(a); return; } s.apply(a); const PosedNodes p(a); for (const Limb& l : s.legs) { const Vector3 e = p.at[(size_t)l.end]; worst = std::max(worst, std::max(std::fabs(std::fabs(e.x) - SKATE_FEET / 2), std::fabs(e.y - s.ankle - bmesh::BOARD_TOP))); } });
      ok(worst < 0.02, "feet off the board by " + std::to_string(worst) + id); }
  }
  std::printf("holds: %ld checks, %ld failed\n", checks, bad); return bad ? 1 : 0;
}
