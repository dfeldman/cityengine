import re,sys
def sub(f,pairs):
    t=open(f).read()
    for a,b in pairs:
        assert t.count(a)==1,(f,t.count(a),a[:70]); t=t.replace(a,b)
    open(f,'w').write(t)
sub('geo/props.hpp',[
('TUNE(double, PROP_SHOP, 0.10);','TUNE(double, PROP_CELL, 50);        // m: the same model at most once in such a square, and never in the next one: 50 m or more from its twin, over tile borders too\nTUNE(double, PROP_SHOP, 0.10);'),
('TUNE(double, PROP_CRATES, 0.6); ','TUNE(double, PROP_CRATES, 0.33);'),
('using Out = std::vector','''/** one of `v` for this square of PROP_CELL m: every fourth model of the list by the square's place in a 2 x 2 pattern, each once (`used`: of one tile and one user, PROP_CELL divides the tile) */
inline const Model* once(const std::vector<const Model*>& v, double x, double z, double h, std::map<std::string, int>& used) { const long cx = (long)std::floor(x / PROP_CELL), cz = (long)std::floor(z / PROP_CELL); const size_t c = (size_t)((cx & 1) + 2 * (cz & 1)); std::vector<const Model*> r; for (size_t i = c; i < v.size(); i += 4) r.push_back(v[i]);
  for (size_t k = 0; k < r.size(); k++) { const Model* m = r[((size_t)(h * r.size()) + k) % r.size()]; if (!used.count(m->file + std::to_string(cx) + "," + std::to_string(cz))) return m; } return nullptr; }
inline void taken(const Model& m, double x, double z, std::map<std::string, int>& used) { used[m.file + std::to_string((long)std::floor(x / PROP_CELL)) + "," + std::to_string((long)std::floor(z / PROP_CELL))] = 1; }
using Out = std::vector'''),
])
t=open('geo/props.hpp').read()
# park: every pick by once(), mark by the path's place (x, z)
i=t.index('  const auto pick = ['); j=t.index('\n',i); t=t[:i]+'  std::map<std::string, int> seen; const auto pick = [&](const std::vector<const Model*>& v, double h, double x, double z) { const Model* m = once(v, x, z, h, seen); if (m) taken(*m, x, z, seen); return m; };'+t[j:]
i=t.index('        if (what < PROP_FIGURE)'); j=t.index('\n      run -= L',i)
t=t[:i]+'''        if (what < PROP_FIGURE) { if (const Model* m = pick(figs, h, x, z)) stand(*m, 0, .4, 1, toPath, 0); }
        else if (what < PROP_ROCKS) { const int n = 1 + (int)(H(x, z, 7) * 3); double along = 0; for (int k = 0; k < n; k++) { const Model* m = pick(rocks, h, x, z); if (!m) break; const double s = (k ? .45 : .8) + .4 * H(x + k, z, 8); if (k) along += m->radius * s + .5; stand(*m, along, .3 + .5 * H(x, z + k, 9), s, 6.283 * H(x + k, z, 10), .16); along += m->radius * s; } }   // different stones side by side
        else if (what < PROP_ROCKS + .1) { if (const Model* m = pick(benches, h, x, z)) stand(*m, 0, 0, 1, toPath, 0); }
        else if (const Model* m = pick(pots, h, x, z)) stand(*m, 0, 0, 1, toPath, 0); }'''+t[j:]
open('geo/props.hpp','w').write(t)
sub('godot/src/goods_port.cpp',[
('const size_t n0 = L.marks.size(); gg::before(','const size_t n0 = L.marks.size(); const int fruit0 = L.fruit, flower0 = L.flowers; gg::before('),
('for (const char* w : {"fruit", "greengrocer", "grocer"}) fruit |= sp.trade.find(w) != std::string::npos; flowers = sp.trade.find("flor") != std::string::npos || sp.trade.find("flower") != std::string::npos;','fruit = L.fruit > fruit0; flowers = L.flowers > flower0;   // (the stand is there: goods knows the trades by its own list)'),
])
f='godot/src/goods_port.cpp'; t=open(f).read()
i=t.index('      if ((fruit || flowers) && L.marks'); j=t.index(' if (log && L.marks.size() > n0) std::fprintf(stderr, "GOODS',i)
t=t[:i]+'''      static thread_local std::string of; static thread_local std::map<std::string, int> seen; if (of != key) { of = key; seen.clear(); }
      const auto one = [&](const std::vector<const pr::Model*>& v, double t, double o) -> const pr::Model* { const auto p = at(t, o); const pr::Model* m = pr::once(v, p[0], p[1], g, seen); if (m) pr::taken(*m, p[0], p[1], seen); return m; };
      if (fruit || flowers) { const auto v = pr::here(fruit ? pr::CRATE : pr::FLOWERS, paris); int n = 0; if (h < pr::PROP_CRATES) for (int k = 0; k < 9 && n < 2; k++) { const double t = (k % 2 ? sp.d1 + .55 + .31 * (k - 1) : sp.d0 - .55 - .31 * k), o = std::max(0., sp.out) + 1.35; if (t < sp.t0 + .3 || t > sp.t1 - .3 || deep(t) < 2.5) continue; const auto p = at(t, o); if (taken(p[0], p[1], .4)) continue; if (const pr::Model* m = one(v, t, o)) { set(*m, t, o); n++; } else break; } if (log) std::fprintf(stderr, "CRATES %s h=%.2f laid %d deep %.1f %.1f\\n", fruit ? "fruit" : "flowers", h, n, deep(sp.d0), deep(sp.d1)); }
      else if (L.marks.size() == n0 && h < pr::PROP_SHOP && deep(sp.d0) > 2.6) { auto v = pr::here(pr::POT, paris); v.erase(std::remove_if(v.begin(), v.end(), [](const pr::Model* m) { return m->radius >= .5; }), v.end()); if (const pr::Model* m = one(v, sp.d0, 0)) for (double t : {sp.d0 - .15 - m->radius, sp.d1 + .15 + m->radius}) set(*m, t, std::max(0., sp.out) + .12 + m->radius); } }'''+t[j:]
open(f,'w').write(t)
sub('godot/src/veg_port.h',[
('float far) {   // three levels by distance; `part0` ends in LOD0_primitive0\n','''float far) {   // three levels by distance; `part0` ends in LOD0_primitive0
      if (!propsParis && part0.rfind("prop-", 0) != 0 && part0.rfind("river", 0) != 0) {   // San Francisco: our own stones for the kit's blocks (owner, 24 Dec), as wide, bedded a sixth deep
        static const bool old = std::getenv("GP_OLDROCKS") != nullptr; const auto v = geo::props::here(geo::props::ROCK, false); const auto r = rockSize.find(part0.substr(0, part0.find(':')));
        if (!old && !v.empty() && r != rockSize.end()) { const double z = m4[14], w = std::sqrt((double)m4[0] * m4[0] + m4[2] * m4[2]) * r->second[0], a = 6.2832 * geo::veg::plantsHash(x, z, 51); const geo::props::Model& P = *v[(size_t)(geo::veg::plantsHash(x, z, 52) * v.size()) % v.size()]; const double k = std::min(w / P.radius, 2.6), hy = std::sqrt((double)m4[5] * m4[5] + m4[4] * m4[4] + m4[6] * m4[6]), ky = k * std::min(1.25, std::max(.8, hy / std::max(.01, w / r->second[0])));
          const float c = (float)(std::cos(a) * k), s = (float)(std::sin(a) * k), n4[16] = {c, 0, -s, 0, 0, (float)ky, 0, 0, s, 0, c, 0, m4[12], (float)(m4[13] + r->second[1] * hy - .16 * P.top * ky), m4[14], 1}; const std::string to = geo::veg::treePart(P.file, 0); const float cut2[4] = {0.f, (float)ROCK_A, (float)ROCK_B, far}; std::string q = to; const size_t at2 = q.rfind(":LOD0_"); for (int l = 0; l < 3; l++) { q[at2 + 4] = (char)('0' + l); put(20 + l, q, x, n4, kind, cut2[l], cut2[l + 1], GARDEN_CELL); } return; } }
'''),
('    const auto rockLevels = [&](','    static std::map<std::string, std::array<double, 2>> rockSize; static std::once_flag rockOnce; std::call_once(rockOnce, [&] { for (const geo::Json& r : rockIdx["rocks"].a) rockSize[r["file"].s] = {r["bounds"]["radius"].num(1), r["bounds"]["bottom"].num(0)}; });\n    const auto rockLevels = [&]('),
('const std::string m = P.model; if (m.rfind("prop:", 0) == 0)','std::string m = P.model; if (!propsParis && m.rfind("rock:", 0) == 0 && m != "rock:river" && !std::getenv("GP_OLDROCKS")) m = "prop:rock"; if (m.rfind("prop:", 0) == 0)'),
('      if (boulders) for (const auto& q : *boulders) if (q.first.rfind("prop-", 0) == 0) { fill','''      static const char* sheet = std::getenv("GP_PROPSHEET"); double sx = 0, sz = 0;   // GP_PROPSHEET=x,z: every prop in rows of ten, 2.6 m apart, there; the list in the log
      if (sheet && std::sscanf(sheet, "%lf,%lf", &sx, &sz) == 2 && sx >= X0 && sx < X0 + TILE && sz >= Z0 && sz < Z0 + TILE) { int n = 0; for (const auto& M : geo::props::lib().all) { geo::boulders::Placed b; b.x = sx + 2.6 * (n % 10); b.z = sz - 3.4 * (n / 10); b.y = h(b.x, b.z); stand(M.file, b, 1, b.y, 130.f); fill(M.file, b); std::fprintf(stderr, "SHEET %d %s %.1f %.1f\\n", n, M.file.c_str(), b.x, b.z); n++; } }
      if (boulders) for (const auto& q : *boulders) if (q.first.rfind("prop-", 0) == 0) { fill'''),
])
