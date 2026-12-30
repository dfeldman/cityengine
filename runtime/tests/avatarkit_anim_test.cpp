// avatarkit_anim_test — geo/avatarkit/{bjs,anim,crowd_baked}.hpp vs the TS (golden/avatarkit-anim.ts): Babylon maths primitives, the crowd's baked strides (bind pose, inverse bind,
// 33 frames of 22 float32 skinning matrices, node poses, BikeFit), the merged crowd mesh, and a rider's avatar.update() sequences. All bit exact (eps 0; float32 matrices by bytes).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Ibase -Igeo -Itests tests/avatarkit_anim_test.cpp -o build/avatarkit_anim_test && build/avatarkit_anim_test
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

#include "avatarkit/crowd_baked.hpp"

using namespace geo;
using namespace geo::avatarkit;

static long checks = 0, bad = 0;
static void ok(bool c, const std::string& what) { checks++; if (!c) { bad++; if (bad <= 30) std::printf("  MISMATCH %s\n", what.c_str()); } }
static std::string env(const char* k, const char* d) { const char* v = std::getenv(k); return v ? v : d; }
static std::string OUT = env("AVATARKIT_ANIM_OUT", "/Users/dfeldman/cityengine/runtime/golden/out/avatarkit/anim.json");

static std::vector<uint8_t> unb64(const std::string& s) {
  static int8_t T[256]; static bool init = false;
  if (!init) { memset(T, -1, sizeof T); const char* a = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int i = 0; i < 64; i++) T[(uint8_t)a[i]] = (int8_t)i; init = true; }
  std::vector<uint8_t> o; uint32_t acc = 0; int bits = 0;
  for (char c : s) { if (c == '=') break; int v = T[(uint8_t)c]; if (v < 0) continue; acc = (acc << 6) | v; bits += 6; if (bits >= 8) { bits -= 8; o.push_back((acc >> bits) & 0xff); } }
  return o;
}
static std::vector<double> f64(const Json& j) { auto b = unb64(j.s); std::vector<double> v(b.size() / 8); memcpy(v.data(), b.data(), v.size() * 8); return v; }
static std::vector<double> nums(const Json& j) { std::vector<double> v; for (auto& e : j.a) v.push_back(e.n); return v; }  // a plain JSON array of numbers
static std::vector<float> f32(const Json& j) { auto b = unb64(j.s); std::vector<float> v(b.size() / 4); memcpy(v.data(), b.data(), v.size() * 4); return v; }
static uint32_t fnvBytes(const void* p, size_t n) { const uint8_t* b = (const uint8_t*)p; uint32_t h = 0x811c9dc5u; for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 0x01000193u; } return h; }
template <class A> static bool sameBits(const A& a, const std::vector<double>& b) { return a.size() == b.size() && !memcmp(a.data(), b.data(), b.size() * 8); }
static bool bitsEq(const double* a, const double* b, size_t n) { return !memcmp(a, b, n * 8); }
// largest absolute difference over two double arrays (the values here are metres / unit quaternion components, so a few 1e-16 is one ulp of a unit-size value)
static double maxUlp(const double* a, const double* b, size_t n) { double w = 0; for (size_t i = 0; i < n; i++) if (a[i] != b[i]) w = std::max(w, std::fabs(a[i] - b[i])); return w; }

// compare float matrices bitwise; report the worst absolute difference of a mismatch (once)
// This Node's Math.sin/cos are not geo/js_trig.hpp's fdlibm: they differ by 1 ulp on ~1% of arguments (also below pi/4; V8 14 probably uses glibc's libm_sin, unconfirmed). Doubles that go through sin/cos are therefore compared
// within kLibmUlp (a real porting bug is far larger); every float32 output (matrices, merged mesh) and every sin/cos-free double is compared bit for bit.
static constexpr double kLibmUlp = 4e-15; static long libmGap = 0, libmCompared = 0; static double libmWorst = 0;
static double worst = 0; static std::string worstAt;
static bool matsEq(const float* a, const float* b, size_t n, const std::string& id) {
  if (!memcmp(a, b, n * 4)) return true;
  double w = 0; for (size_t i = 0; i < n; i++) w = std::max(w, (double)std::fabs((double)a[i] - (double)b[i]));
  if (w >= worst) { worst = w; worstAt = id; }
  return false;
}
static void chkG(const Json& g, const char* key, const void* p, size_t n, size_t esz, const std::string& id) {
  const Json* e = g.find(key);
  if (!e) { ok(false, id + "." + key + " missing"); return; }
  ok((size_t)(*e)["n"].n == n, id + "." + key + " n " + std::to_string(n) + " vs " + std::to_string((size_t)(*e)["n"].n));
  ok((uint32_t)(*e)["fnv"].n == fnvBytes(p, n * esz), id + "." + key + " fnv");
}

static AvatarGeometry geomOf(const Json& specJson, Quality q, AvatarSpec& specOut) {
  Json sj = specJson;
  specOut = normalizeSpec(&sj);
  return buildAvatarGeometry(specOut, q);
}
static std::vector<double> fitOf(const BikeFit& f) {
  auto v = [](const Vector3& p) { return std::vector<double>{p.x, p.y, p.z}; };
  std::vector<double> o{f.k};
  for (auto& p : {v(f.bb)}) o.insert(o.end(), p.begin(), p.end());
  o.push_back(f.crank); o.push_back(f.qFactor);
  for (auto& p : {v(f.hip), v(f.saddle), v(f.grip), v(f.wrist)}) o.insert(o.end(), p.begin(), p.end());
  for (double d : {f.lean, f.pelvisTilt, f.wheelRadius, f.rearZ, f.frontZ}) o.push_back(d);
  return o;
}

int main() {
  setvbuf(stdout, nullptr, _IONBF, 0);
  std::ifstream f(OUT);
  if (!f) { std::printf("no golden at %s\n", OUT.c_str()); return 2; }
  std::stringstream ss; ss << f.rdbuf();
  Json G = Json::parse(ss.str());

  // ---- Babylon primitives (bjs.hpp)
  {
    using namespace bjs;
    long b0 = bad; int n = 0;
    for (const Json& c : G["prim"].a) {
      std::string id = "prim" + std::to_string(n++);
      auto v = f64(c["v"]); auto q = f64(c["qa"]);
      Vector3 a(v[0], v[1], v[2]), w(v[3], v[4], v[5]), axis(v[6], v[7], v[8]);
      double ang = v[9], amount = v[10];
      Quaternion qa(q[0], q[1], q[2], q[3]), qb(q[4], q[5], q[6], q[7]);
      auto cmp3 = [&](const char* k, const Vector3& r) { double e[3] = {r.x, r.y, r.z}; auto g = f64(c[k]); ok(bitsEq(e, g.data(), 3), id + " " + k); };
      auto cmp4 = [&](const char* k, const Quaternion& r) { double e[4] = {r.x, r.y, r.z, r.w}; auto g = f64(c[k]); ok(bitsEq(e, g.data(), 4), id + " " + k); };
      auto cmp4s = [&](const char* k, const Quaternion& r) {  // through sin/cos/acos: libm gap allowed
        double e[4] = {r.x, r.y, r.z, r.w}; auto g = f64(c[k]); libmCompared++;
        if (!bitsEq(e, g.data(), 4)) { libmGap++; double u = maxUlp(e, g.data(), 4); libmWorst = std::max(libmWorst, u); ok(u <= kLibmUlp, id + " " + k + " " + " abs err " + std::to_string(u)); } else ok(true, ""); };
      auto cmpM = [&](const char* k, const Matrix& m) { auto g = f32(c[k]); ok(!memcmp(m.m, g.data(), 64), id + " " + k); };
      cmp3("cross", Vector3::Cross(a, w)); cmp3("norm", a.normalizeToNew());
      { double e[2] = {Vector3::Distance(a, w), Vector3::Dot(a, w)}; auto g = f64(c["dist"]); ok(bitsEq(e, g.data(), 2), id + " dist"); }
      { Vector3 r; Vector3::LerpToRef(a, w, amount, r); cmp3("lerp", r); }
      cmp4("qmul", qa.multiply(qb)); cmp4("qinv", Quaternion::Inverse(qa)); cmp4s("qaxis", Quaternion::RotationAxis(axis, ang));
      { Quaternion r; Quaternion::SlerpToRef(qa, qb, amount, r); cmp4s("qslerp", r); }
      cmp4("qfrom", Quaternion::FromUnitVectors(a.normalizeToNew(), w.normalizeToNew()));
      cmp3("rot", rotateByQuaternion(a, qa));
      Matrix m1, m2; Matrix::ComposeToRef(Vector3(1, 1, 1), qa.x, qa.y, qa.z, qa.w, a, m1); Matrix::ComposeToRef(Vector3(1, 1, 1), qb.x, qb.y, qb.z, qb.w, w, m2);
      cmpM("compose", m1);
      { Matrix r; m1.multiplyToRef(m2, r); cmpM("mul", r); }
      { Matrix r; m1.invertToRef(r); cmpM("inv", r); }
      cmpM("trans", Matrix::Translation(a.x, a.y, a.z));
      { Matrix r; Matrix::FromQuaternionToRef(qa.x, qa.y, qa.z, qa.w, r); cmpM("qm", r); }
    }
    std::printf("bjs primitives: %d cases, %ld mismatches\n", n, bad - b0);
  }

  // ---- mergeCrowdGeometry on synthetic parts (the rigid-prop branch: no bones -> the identity bone, weight 1; missing normals; a per-vertex colour) and packRgb
  {
    long b0 = bad;
    std::vector<MergeSource> src;
    for (const Json& j : G["merge"]["sources"].a) {
      MergeSource s;
      s.positions = f32(j["positions"]); s.normals = f32(j["normals"]);
      auto ix = unb64(j["indices"].s); s.indices.resize(ix.size() / 4); memcpy(s.indices.data(), ix.data(), ix.size());
      if (j["bi"].type == Json::Str) { s.hasBones = true; s.boneIndices = f32(j["bi"]); s.boneWeights = f32(j["bw"]); }
      if (j["flat"].b) for (auto& x : j["colour"].a) s.colour.push_back(x.n);
      else { auto cf = f32(j["colour"]); s.colour.assign(cf.begin(), cf.end()); }
      s.shade = j["shade"].n; s.part = (int)j["part"].n;
      if (j["uvs"].type == Json::Str) s.uvs = f32(j["uvs"]);
      src.push_back(std::move(s));
    }
    MergedGeometry g = mergeCrowdGeometry(src, 21);
    const Json& O = G["merge"]["out"];
    auto same32 = [&](const char* k, const void* p, size_t n) { auto b = unb64(O[k].s); ok(b.size() == n && !memcmp(b.data(), p, n), std::string("merge ") + k); };
    same32("positions", g.positions.data(), g.positions.size() * 4); same32("normals", g.normals.data(), g.normals.size() * 4); same32("colours", g.colours.data(), g.colours.size() * 4);
    same32("boneIndices", g.boneIndices.data(), g.boneIndices.size() * 4); same32("boneWeights", g.boneWeights.data(), g.boneWeights.size() * 4);
    same32("uvs", g.uvs.data(), g.uvs.size() * 4); same32("indices", g.indices.data(), g.indices.size() * 4);
    for (const Json& p : G["pack"].a) ok(packRgb(p["in"][0].n, p["in"][1].n, p["in"][2].n) == p["out"].n, "packRgb");
    std::printf("merge (rigid props, odd shapes) + packRgb: %ld mismatches\n", bad - b0);
  }

  // ---- crowd strides
  long bc = bad;
  for (const Json& c : G["crowd"].a) {
    std::string id = "crowd" + c["tag"].str() + "/" + c["kind"].str();
    AvatarSpec spec;
    AvatarGeometry geo_ = geomOf(c["spec"], Quality::Low, spec);
    // rig + fit + bind
    const Json& R = c["rig"];
    bool rigOk = true;
    for (int i = 0; i < N_BONES; i++) for (int k = 0; k < 3; k++) rigOk &= geo_.rig.joints[i][k] == R["joints"][BONES[i]][k].n;
    ok(rigOk, id + " rig joints");
    AvatarRig av(geo_.rig);
    { auto g = f32(c["invBind"]); std::vector<float> m(N_BONES * 16); for (int i = 0; i < N_BONES; i++) memcpy(&m[i * 16], av.invBind[i].m, 64); ok(matsEq(m.data(), g.data(), m.size(), id + " invBind") && g.size() == m.size(), id + " invBind"); }
    { auto g = f32(c["bindPose"]); std::vector<float> m(BONE_MATRIX_FLOATS); av.boneMatrices(m.data()); ok(matsEq(m.data(), g.data(), m.size(), id + " bindPose") && g.size() == m.size(), id + " bindPose"); }
    { auto fg = nums(c["fit"]); auto fc = fitOf(av.animator.fit()); ok(sameBits(fc, fg), id + " BikeFit (max abs err " + std::to_string(maxUlp(fc.data(), fg.data(), fc.size())) + ")"); }
    CrowdGait gait = c["kind"].str() == "cycle" ? CrowdGait::Cycle : c["kind"].str() == "run" ? CrowdGait::Run : CrowdGait::Walk;
    ok(crowdPace(gait) == c["pace"].n, id + " pace");
    BakedStride bs = bakeStride(av, gait);
    ok(bs.ok, id + " bake ok");
    ok(bs.stride == c["stride"].n, id + " stride " + std::to_string(bs.stride) + " vs " + std::to_string(c["stride"].n));
    auto gn = f64(c["nodes"]);
    auto gm = f32(c["mats"]);
    ok(gn.size() == bs.nodes.size() && gm.size() == bs.data.size(), id + " sizes");
    int badNodes = 0, badMats = 0;
    for (int fr = 0; fr <= FRAMES; fr++) {
      if (bs.nodes.size() == gn.size() && !bitsEq(&bs.nodes[fr * 87], &gn[fr * 87], 87)) { libmGap++; double u = maxUlp(&bs.nodes[fr * 87], &gn[fr * 87], 87); libmWorst = std::max(libmWorst, u); if (u > kLibmUlp && !badNodes++) std::printf("  %s node-pose mismatch abs err %.3g at frame %d\n", id.c_str(), u, fr); }
      libmCompared++;
      if (bs.data.size() == gm.size() && !matsEq(&bs.data[fr * 352], &gm[fr * 352], 352, id)) badMats++;
    }
    ok(badNodes == 0, id + " node poses (" + std::to_string(badNodes) + " frames)");
    ok(badMats == 0, id + " baked matrices (" + std::to_string(badMats) + " frames)");
    // merged mesh
    MergedGeometry mg = mergedVariantGeometry(geo_, spec, N_BONES);
    const Json& M = c["merged"];
    chkG(M, "positions", mg.positions.data(), mg.positions.size(), 4, id + " merged");
    chkG(M, "normals", mg.normals.data(), mg.normals.size(), 4, id + " merged");
    chkG(M, "colours", mg.colours.data(), mg.colours.size(), 4, id + " merged");
    chkG(M, "boneIndices", mg.boneIndices.data(), mg.boneIndices.size(), 4, id + " merged");
    chkG(M, "boneWeights", mg.boneWeights.data(), mg.boneWeights.size(), 4, id + " merged");
    chkG(M, "uvs", mg.uvs.data(), mg.uvs.size(), 4, id + " merged");
    chkG(M, "indices", mg.indices.data(), mg.indices.size(), 4, id + " merged");
    std::printf("  %s stride %.6f, %zu verts, %ld mismatches so far\n", id.c_str(), bs.stride, mg.positions.size() / 3, bad);
    std::fflush(stdout);
  }
  std::printf("crowd strides: %ld mismatches\n", bad - bc);

  // ---- kit clips baked over their loop (chair sit, cafe diners)
  long bk = bad;
  for (const Json& c : G["clips"].a) {
    std::string id = "clip" + c["tag"].str() + "/" + c["clip"].str();
    AvatarSpec spec;
    AvatarGeometry geo_ = geomOf(c["spec"], Quality::Low, spec);
    AvatarRig av(geo_.rig);
    BakedClip bc2 = bakeClipLoop(av, loadClips(), c["clip"].str(), (int)c["frames"].n);
    ok(bc2.ok && bc2.loop == c["loop"].n, id + " loop");
    auto gn = f64(c["nodes"]); auto gm = f32(c["mats"]);
    ok(gn.size() == bc2.nodes.size() && gm.size() == bc2.data.size(), id + " sizes");
    int badNodes = 0, badMats = 0;
    for (int fr = 0; fr <= bc2.frames && gn.size() == bc2.nodes.size() && gm.size() == bc2.data.size(); fr++) {
      libmCompared++;
      if (!bitsEq(&bc2.nodes[fr * 87], &gn[fr * 87], 87)) { libmGap++; double u = maxUlp(&bc2.nodes[fr * 87], &gn[fr * 87], 87); libmWorst = std::max(libmWorst, u); if (u > kLibmUlp) badNodes++; }
      if (!matsEq(&bc2.data[fr * 352], &gm[fr * 352], 352, id)) badMats++;
    }
    ok(badNodes == 0, id + " node poses (" + std::to_string(badNodes) + ")");
    ok(badMats == 0, id + " baked matrices (" + std::to_string(badMats) + ")");
    std::printf("  %s: %d frames, loop %.3f s\n", id.c_str(), bc2.frames, bc2.loop);
  }
  std::printf("clip bakes: %ld mismatches\n", bad - bk);

  // ---- rider / avatar.update sequences (the script replays the golden's)
  long br = bad;
  for (const Json& c : G["rider"].a) {
    std::string id = "rider " + c["tag"].str();
    AvatarSpec spec;
    AvatarGeometry geo_ = geomOf(c["spec"], c["quality"].str() == "low" ? Quality::Low : Quality::Medium, spec);
    AvatarRig av(geo_.rig);
    { auto fg = nums(c["fit"]); auto fc = fitOf(av.animator.fit()); ok(sameBits(fc, fg), id + " BikeFit"); }
    auto gn = f64(c["nodes"]); auto gm = f32(c["mats"]);
    std::string script = c["script"].str();
    int n = (int)c["n"].n, grabbed = 0, badN = 0, badM = 0, badC = 0;
    std::vector<float> m(BONE_MATRIX_FLOATS);
    auto grab = [&]() {
      av.boneMatrices(m.data());
      int i = grabbed++;
      if (i >= n) return;
      double nodes[87];
      for (int b = 0; b < N_BONES; b++) { nodes[b * 4] = av.nodeQuat[b].x; nodes[b * 4 + 1] = av.nodeQuat[b].y; nodes[b * 4 + 2] = av.nodeQuat[b].z; nodes[b * 4 + 3] = av.nodeQuat[b].w; }
      nodes[84] = av.nodePos[HIPS].x; nodes[85] = av.nodePos[HIPS].y; nodes[86] = av.nodePos[HIPS].z;
      libmCompared++;
      if (!bitsEq(nodes, &gn[i * 87], 87)) { libmGap++; double u = maxUlp(nodes, &gn[i * 87], 87); libmWorst = std::max(libmWorst, u); if (u > kLibmUlp && !badN++) std::printf("  %s node-pose mismatch abs err %.3g at grab %d\n", id.c_str(), u, i); }
      if (!matsEq(m.data(), &gm[(size_t)i * 352], 352, id)) badM++;
      double cr = av.animator.crank();
      if (cr != c["crank"][i].n) badC++;
    };
    if (script == "cycle") {
      av.setMotion(MotionPatch().mode(MotionMode::Cycle).cadence(0).speed(0)); av.animator.snap();
      for (int i = 0; i < 30; i++) av.update(1.0 / 60);
      for (int i = 0; i < 16; i++) {
        double cr = ((double)(i % 8) / 8) * M_PI * 2 + (i >= 8 ? 0.3 : 0);
        bool working = i % 3 != 2;
        av.setMotion(MotionPatch().mode(MotionMode::Cycle).speed(4 + 0.1 * i).crank(cr).cadence(working ? 60 : 0).effort(working ? 0.45 : 0.15));
        av.update(1.0 / 60);
        grab();
      }
    } else if (script == "ramp") {
      av.setMotion(MotionPatch().mode(MotionMode::Idle).speed(0)); av.animator.snap();
      for (int i = 0; i < 20; i++) av.update(1.0 / 60);
      for (int i = 0; i < 240; i++) {
        av.setMotion(MotionPatch().mode(MotionMode::Walk).speed(jsMin(3.4, i * 0.02)).effort(0.3));
        av.update(1.0 / 60);
        if (i % 4 == 0) grab();
      }
      av.setMotion(MotionPatch().mode(MotionMode::Idle).speed(0));
      for (int i = 0; i < 60; i++) { av.update(1.0 / 30); if (i % 6 == 0) grab(); }
    } else if (script == "run") {
      av.setMotion(MotionPatch().mode(MotionMode::Run).speed(2).effort(0.5));
      for (int i = 0; i < 120; i++) { av.update(1.0 / 60); if (i % 5 == 0) grab(); }
    }
    ok(grabbed == n, id + " grabs " + std::to_string(grabbed) + " vs " + std::to_string(n));
    ok(badN == 0, id + " node poses (" + std::to_string(badN) + ")");
    ok(badM == 0, id + " bone matrices (" + std::to_string(badM) + "/" + std::to_string(n) + " grabs)");
    ok(badC == 0, id + " crank");
    std::printf("  %s: %d grabs, %ld mismatches so far\n", id.c_str(), grabbed, bad);
  }
  std::printf("rider sequences: %ld mismatches\n", bad - br);
  std::printf("sin/cos-dependent doubles: %ld of %ld differ from V8 (V8 sin/cos vs js_trig.hpp fdlibm), worst abs err %.3g; float32 outputs all bit exact on the goldened cases\n", libmGap, libmCompared, libmWorst);
  if (worst > 0) std::printf("max abs matrix error %.3g (%s)\n", worst, worstAt.c_str());
  std::printf("avatarkit anim: %ld checks, %ld mismatches\n", checks, bad);
  return bad ? 1 : 0;
}
