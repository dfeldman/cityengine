#pragma once
// cast_runner.hpp — runners in sports clothes out of the dressed grown-ups in jeans: the trousers cut off above the knee over bare legs (shorts), or drawn close to the leg (leggings). The top and the shoes stay; colours: sporty(). Tag J.
namespace geo::cast {
struct RunnerFrom { const char* name; bool shorts; };
inline const RunnerFrom RUNNER_FROM[] = {{"t-shirt and jeans, f", true}, {"t-shirt and jeans, f", false}, {"t-shirt and jeans, m", true}, {"t-shirt and jeans, m", false}, {"knitted hoodie", false}, {"green_and_white_hoodie", true}};
constexpr float SHORTS_LONG = .58f, SHORTS_LOOSE = 1.07f, LEG_THICK = 1.f;      // of the thigh covered; how wide the legs of the shorts stand; how thick the legs are
inline float legRadius(float t, bool shin) {      // m on a 1.72 m body, from the top of the bone to its end
  static const float A[5] = {.088f, .078f, .068f, .058f, .053f}, B[5] = {.053f, .056f, .050f, .040f, .035f}; const float* r = shin ? B : A; t = std::clamp(t, 0.f, 1.f) * 4; const int i = std::min(3, (int)t); return (r[i] + (r[i + 1] - r[i]) * (t - i)) * LEG_THICK; }
inline bool asRunner(const Person& A, bool shorts, Person& P) {
  P = A; P.tags = "J"; P.low.clear(); int slot = -1; for (int k = 0; k < SLOTS; k++) if ((int)A.wear[k].type == W_DENIM) slot = k; if (slot < 0) return false; const uint8_t cloth = (uint8_t)(DYE_A + slot);
  const float S = A.height / 1.72f, hip = A.joint[THIGH_A].y, knee = A.joint[SHIN_A].y, cut = hip - (hip - knee) * SHORTS_LONG;
  const Vertex *skin = nullptr, *plain = nullptr; float best = 9; for (auto& v : A.lod[0].v) { if (v.mat == SKIN && (v.bone[0] == FOREARM_A || v.bone[0] == HAND_A) && (!skin || (v.bone[0] == FOREARM_A && skin->bone[0] != FOREARM_A))) skin = &v; if (v.mat == cloth) { const float d = std::fabs(v.p[1] - (hip + knee) / 2) + (v.n[2] < 90 ? .5f : 0); if (d < best) best = d, plain = &v; } } if (!skin || !plain) return false;
  const Vertex sk = *skin, pl = *plain;
  for (Mesh& m : P.lod) {
    if (shorts) { std::vector<uint32_t> out; const auto old = m.i; for (size_t t = 0; t + 2 < old.size(); t += 3) { const uint32_t q[3] = {old[t], old[t + 1], old[t + 2]}; bool leg = true; int under = 0; for (uint32_t k : q) leg = leg && m.v[k].mat == cloth, under += m.v[k].p[1] < cut; if (!leg || !under || under == 3) { out.insert(out.end(), q, q + 3); continue; }
        std::vector<uint32_t> up, dn; for (int k = 0; k < 3; k++) { const uint32_t a = q[k], b = q[(k + 1) % 3]; const bool ua = m.v[a].p[1] >= cut, ub = m.v[b].p[1] >= cut; (ua ? up : dn).push_back(a); if (ua != ub) { Vertex n = m.v[a]; const Vertex o = m.v[b]; const float u = (cut - n.p[1]) / (o.p[1] - n.p[1]); for (int e = 0; e < 3; e++) n.p[e] += (o.p[e] - n.p[e]) * u, n.n[e] = (int8_t)(n.n[e] + (o.n[e] - n.n[e]) * u); n.p[1] = cut; up.push_back((uint32_t)m.v.size()); m.v.push_back(n); n.p[1] = cut - 1e-5f; dn.push_back((uint32_t)m.v.size()); m.v.push_back(n); } }
        for (auto* f : {&up, &dn}) for (size_t k = 2; k < f->size(); k++) out.insert(out.end(), {(*f)[0], (*f)[k - 1], (*f)[k]}); } m.i = out; }
    for (Vertex& v : m.v) { if (v.mat != cloth) continue; v.uv[0] = pl.uv[0]; v.uv[1] = pl.uv[1]; const float y = v.p[1]; if (y > hip + .02f) continue;
      const int th = (v.p[0] > 0) == (A.joint[THIGH_A].x > 0) ? THIGH_A : THIGH_B; const bool low = y < knee; const Vec a = A.joint[low ? th + 1 : th], b = A.joint[low ? th + 2 : th + 1]; const float t = (a.y - y) / std::max(.01f, a.y - b.y), cx = a.x + (b.x - a.x) * t, cz = a.z + (b.z - a.z) * t - (low ? .014f * std::sin(3.14159f * std::clamp(t, 0.f, 1.f)) : -.006f); const bool bare = shorts && y < cut;
      const float dx = v.p[0] - cx, dz = v.p[2] - cz, r = std::hypot(dx, dz) + 1e-5f, R = legRadius(t, low) * S; float to = r; if (bare) to = R; else if (shorts) to = r * (1 + (SHORTS_LOOSE - 1) * smooth(hip - .04f, cut, y)); else to = r + (R * 1.05f - r) * smooth(hip, hip - .16f, y);
      v.p[0] = cx + dx / r * to; v.p[2] = cz + dz / r * to; const float k = bare ? 1.f : shorts ? 0.f : smooth(hip - .04f, hip - .16f, y); if (k > 0) { const Vec n = norm(Vec{v.n[0] / 127.f, v.n[1] / 127.f, v.n[2] / 127.f} * (1 - k) + Vec{dx / r, 0, dz / r} * k); v.n[0] = (int8_t)(n.x * 127); v.n[1] = (int8_t)(n.y * 127); v.n[2] = (int8_t)(n.z * 127); v.ao = 255; }
      if (bare) { v.mat = SKIN; v.uv[0] = sk.uv[0]; v.uv[1] = sk.uv[1]; v.layer = sk.layer; v.zones = sk.zones; } } }
  return true;
}
}  // namespace geo::cast
