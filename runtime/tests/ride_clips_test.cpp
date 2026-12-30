// ride_clips_test — geo/avatarkit/ride_clips.hpp (avatarkit anim/ride.ts addRideClips) vs runtime/tests/golden/ride-clips.json (golden/ride-clips.ts): the three riding clips' frames,
// rot and hips float64 arrays, by bytes. Run from the repo root.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/ride_clips_test.cpp -o runtime/build/ride_clips_test
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "avatarkit/ride_clips.hpp"
#include "golden.hpp"

using namespace geo::avatarkit;
using geo::Json;

static std::vector<double> unb64(const std::string& s) {
  static int T[256]; static bool init = false;
  if (!init) { for (int i = 0; i < 256; i++) T[i] = -1; const char* c = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int i = 0; i < 64; i++) T[(unsigned char)c[i]] = i; init = true; }
  std::vector<unsigned char> b; int v = 0, bits = 0;
  for (unsigned char ch : s) { if (T[ch] < 0) continue; v = (v << 6) | T[ch]; bits += 6; if (bits >= 8) { bits -= 8; b.push_back((unsigned char)((v >> bits) & 255)); } }
  std::vector<double> d(b.size() / 8); std::memcpy(d.data(), b.data(), d.size() * 8); return d;
}

int main() {
  geo::golden::Lines f("runtime/tests/golden/ride-clips.json");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::string text; f.next(text);
  const Json& g = f.rec(text);
  ClipSet set = loadClipSet("/Users/dfeldman/avatarkit/public/mh/anim/ual.json");
  addRideClips(set);
  const size_t n1 = set.clips.size();
  addRideClips(set);
  long checks = 0, bad = 0;
  auto chk = [&](bool ok, const std::string& w) { checks++; if (!ok) { bad++; if (bad <= 8) std::printf("  FAIL %s\n", w.c_str()); } };
  chk(g["idempotent"].b && n1 == set.clips.size(), "idempotent");
  for (auto& kv : g["clips"].o) {
    const Clip* c = set.find(kv.first);
    if (kv.second.type == Json::Null) { chk(c == nullptr, kv.first + " absent"); continue; }
    chk(c != nullptr, kv.first + " present");
    if (!c) continue;
    const std::vector<double> rot = unb64(kv.second["rot"].s), hips = unb64(kv.second["hips"].s);
    chk(c->frames == (int)kv.second["frames"].n && c->loop == kv.second["loop"].b, kv.first + " frames/loop");
    chk(rot.size() == c->rot.size() && std::memcmp(rot.data(), c->rot.data(), rot.size() * 8) == 0, kv.first + " rot");
    chk(hips.size() == c->hips.size() && std::memcmp(hips.data(), c->hips.data(), hips.size() * 8) == 0, kv.first + " hips");
  }
  std::printf("ride_clips: %ld checks, %ld failed\n", checks, bad);
  return bad || checks < 10 ? 1 : 0;
}
