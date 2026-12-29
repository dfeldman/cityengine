// ride_fit_test — geo/avatarkit/ride_fit.hpp (avatarkit render/two-wheeler.ts measureRideFit), geo/two_wheelers.hpp mountFor(kind, fit) / poseOf / hash01, and the two-wheelers.ts variant() order
// (settle the ride clip, measure the fit, bake the loop) vs port/tests/golden/ride-fit.json (golden/ride-fit.ts). The fit is compared by bytes, the mounts and baked matrices by bytes, hash01
// to 1e-9 (V8's Math.sin and fdlibm differ by an ulp now and then, times 43758).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/ride_fit_test.cpp -lz -o port/build/ride_fit_test
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "avatarkit/crowd_baked.hpp"
#include "golden.hpp"
#include "avatarkit/ride_clips.hpp"
#include "avatarkit/ride_fit.hpp"
#include "two_wheelers.hpp"

using namespace geo;
using namespace geo::avatarkit;

static std::vector<uint8_t> unb64(const std::string& s) {
  static int8_t T[256]; static bool init = false;
  if (!init) { memset(T, -1, sizeof T); const char* a = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int i = 0; i < 64; i++) T[(uint8_t)a[i]] = (int8_t)i; init = true; }
  std::vector<uint8_t> o; uint32_t acc = 0; int bits = 0;
  for (char c : s) { if (c == '=') break; int v = T[(uint8_t)c]; if (v < 0) continue; acc = (acc << 6) | v; bits += 6; if (bits >= 8) { bits -= 8; o.push_back((acc >> bits) & 0xff); } }
  return o;
}
static std::vector<double> f64(const Json& j) { auto b = unb64(j.s); std::vector<double> v(b.size() / 8); memcpy(v.data(), b.data(), v.size() * 8); return v; }
static std::vector<float> f32(const Json& j) { auto b = unb64(j.s); std::vector<float> v(b.size() / 4); memcpy(v.data(), b.data(), v.size() * 4); return v; }
static long checks = 0, bad = 0;
static void ok(bool c, const std::string& w) { checks++; if (!c) { bad++; if (bad <= 20) std::printf("  FAIL %s\n", w.c_str()); } }
static bool bitsEq(const double* a, const double* b, size_t n) { return !memcmp(a, b, n * 8); }
static double maxDiff(const double* a, const double* b, size_t n) { double w = 0; for (size_t i = 0; i < n; i++) w = std::max(w, std::fabs(a[i] - b[i])); return w; }

static twowheel::Fit toFit(const RideFit& f) {
  twowheel::Fit o; o.low = f.low;
  o.hip = {f.hip[0], f.hip[1], f.hip[2]}; o.hand = {f.hand[0], f.hand[1], f.hand[2]}; o.foot = {f.foot[0], f.foot[1], f.foot[2]};
  return o;
}
static std::vector<double> mountVec(const twowheel::Mount& m) { return {m.root.x, m.root.y, m.root.z, m.grip.x, m.grip.y, m.grip.z, m.foot.x, m.foot.y, m.foot.z}; }

int main() {
  golden::Lines f("port/tests/golden/ride-fit.json");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::string text; f.next(text);
  const Json& G = f.rec(text);
  ClipSet set = loadClips();
  addRideClips(set);
  const char* kinds[4] = {"kick", "vespa", "moto", "cruiser"};
  for (const Json& c : G["cases"].a) {
    const std::string id = "case" + c["tag"].str() + "/" + c["pose"].str();
    Json sj = c["spec"];
    AvatarSpec spec = normalizeSpec(&sj);
    AvatarGeometry g = buildAvatarGeometry(spec, Quality::Low);
    AvatarRig av(g.rig);
    RideFit fit;
    BakedClip bc = bakeClipLoop(av, set, c["clip"].str(), (int)c["frames"].n, [&](AvatarRig& a) { fit = measureRideFit(g, a); });
    ok(bc.ok && bc.loop == c["loop"].n, id + " loop");
    const std::vector<double> want = f64(c["fit"]);
    const double got[10] = {fit.low, fit.hip[0], fit.hip[1], fit.hip[2], fit.hand[0], fit.hand[1], fit.hand[2], fit.foot[0], fit.foot[1], fit.foot[2]};
    ok(want.size() == 10 && bitsEq(got, want.data(), 10), id + " fit (max abs diff " + std::to_string(want.size() == 10 ? maxDiff(got, want.data(), 10) : -1.0) + ")");
    if (want.size() == 10) std::printf("  %s fit low %.6f hip y %.6f hand %.4f,%.4f,%.4f foot %.4f,%.4f,%.4f\n", id.c_str(), got[0], got[2], got[4], got[5], got[6], got[7], got[8], got[9]);
    const twowheel::Fit tf = toFit(fit);
    for (int k = 0; k < 4; k++) {
      const std::vector<double> m = mountVec(twowheel::mountFor((twowheel::Kind)k, &tf)), w = f64(c["mounts"][kinds[k]]);
      ok(w.size() == 9 && bitsEq(m.data(), w.data(), 9), id + " mount " + kinds[k]);
    }
    const std::vector<double> gn = f64(c["nodes"]); const std::vector<float> gm = f32(c["mats"]);
    ok(gn.size() == bc.nodes.size() && gm.size() == bc.data.size(), id + " bake sizes");
    if (gn.size() == bc.nodes.size() && gm.size() == bc.data.size()) {
      int badFrames = 0;
      for (int fr = 0; fr <= bc.frames; fr++) {
        const bool nodesOk = maxDiff(&bc.nodes[fr * 87], &gn[fr * 87], 87) <= 4e-15;   // sin/cos in the clip retarget: the libm gap of avatarkit_anim_test
        const bool matsOk = !memcmp(&bc.data[(size_t)fr * 352], &gm[(size_t)fr * 352], 352 * 4);
        if (!nodesOk || !matsOk) badFrames++;
      }
      ok(badFrames == 0, id + " baked frames (" + std::to_string(badFrames) + " differ)");
    }
  }
  const Json& N = G["nulls"];
  for (int k = 0; k < 4; k++) { const std::vector<double> m = mountVec(twowheel::mountFor((twowheel::Kind)k)), w = f64(N[kinds[k]]); ok(w.size() == 9 && bitsEq(m.data(), w.data(), 9), std::string("mount null ") + kinds[k]); }
  for (int k = 0; k < 4; k++) ok(twowheel::poseOf((twowheel::Kind)k) == (G["pose"].a[k].str() == "stand" ? 0 : G["pose"].a[k].str() == "moto" ? 2 : 1), std::string("pose ") + kinds[k]);
  const std::vector<double> H = f64(G["hashes"]);
  size_t hi = 0; double worst = 0;
  for (int id = 0; id < 400; id++) for (int k : {1, 2, 3, 4, 5, 9}) { const double h = twowheel::hash01(id * 7 + 1, k); worst = std::max(worst, std::fabs(h - H[hi])); hi++; }
  ok(hi == H.size() && worst < 1e-9, "hash01 (worst " + std::to_string(worst) + ")");
  std::printf("ride_fit: %ld checks, %ld failed\n", checks, bad);
  return bad || checks < 15 ? 1 : 0;
}
