// steep_ride — wheels and camera against the DRAWN ground on the steepest piece of every street, up and down, at two speeds, several seeds. Headless; the rides first, then the tiles they crossed are built and compared.
//   steep_ride san-francisco [seeds 3] [part 0] [of 1]      LEAST=.08 the grade from which a street counts; ONLY=Taylor,Locust; TRACE=1 every compared step of those; OUT=file: the worst places as lines
#define main free_rider_main
#include "free_rider_test.cpp"
#undef main
#define main hills_main
#define Town HillsTown
#include "hills_check.cpp"
#undef main
#undef Town

struct Seen { float x, z, yF, yR, h, ex, ey, ez, v, g; int street; bool down, fast, air, edge; };
struct Bad { double d = 0; double x = 0, z = 0, y = 0, v = 0; std::string name; bool down = false, fast = false; };
struct Tally { std::string what; double limit; long n = 0, over = 0; double most = -9; std::vector<float> all; std::map<std::string, Bad> worst;
  void add(double d, const Seen& s, const std::string& name) { if (!std::isfinite(d)) return; n++; all.push_back((float)d); most = std::max(most, d); if (d <= limit) return; over++; auto& w = worst[name]; if (d > w.d) w = {d, s.x, s.z, s.yF, s.v, name, s.down, s.fast}; }
  void print() { std::sort(all.begin(), all.end()); const auto q = [&](double p) { return all.empty() ? 0.f : all[(size_t)(p * (all.size() - 1))]; }; std::printf("%-44s n %8ld  over %.2f: %7ld (%.3f %%)  most %.2f m  middle %.3f  99 %% %.3f\n", what.c_str(), n, limit, over, 100. * over / std::max(1L, n), most, q(.5), q(.99));
    std::vector<Bad> b; for (auto& w : worst) b.push_back(w.second); std::sort(b.begin(), b.end(), [](const Bad& a, const Bad& c) { return a.d > c.d; }); for (size_t i = 0; i < b.size() && i < 10; i++) std::printf("   %.2f m  %.1f,%.1f y %.1f  %s %s v %.1f  %s\n", b[i].d, b[i].x, b[i].z, b[i].y, b[i].down ? "down" : "up", b[i].fast ? "fast" : "", b[i].v, b[i].name.c_str());
    if (const char* o = std::getenv("OUT")) if (FILE* f = std::fopen(o, "a")) { for (auto& w : b) std::fprintf(f, "%s|%.3f|%.1f|%.1f|%.1f|%s|%d%d\n", what.c_str(), w.d, w.x, w.z, w.y, w.name.c_str(), w.down, w.fast); std::fprintf(f, "SUM|%s|%ld|%ld|%.3f\n", what.c_str(), n, over, most); std::fclose(f); } }
};

int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = ENGINE_REPO; const int seeds = argc > 2 ? std::atoi(argv[2]) : 3, part = argc > 3 ? std::atoi(argv[3]) : 0, of = argc > 4 ? std::atoi(argv[4]) : 1; const double least = std::getenv("LEAST") ? std::atof(std::getenv("LEAST")) : .08; const char* only = std::getenv("ONLY");
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  std::vector<Seen> seen; std::vector<std::string> streets; std::set<std::pair<int, int>> want; double T = 0;
  { Town c(name, 0); T = c.cd.TILE; struct X { const ride::RideEdge* e; double s, g; }; std::map<std::string, X> by;
    for (auto& e : c.rides.edgeList) { if (e.foot || e.noBike || !e.hasHeights || e.length < 30 || e.name.empty()) continue; if (only) { std::stringstream in(only); std::string w; bool y = false; while (std::getline(in, w, ',')) y = y || std::string(e.name).rfind(w, 0) == 0; if (!y) continue; }
      std::vector<ProfPt> pp; for (auto& p : e.points) pp.push_back({p.x, p.z}); for (double s = 10; s <= e.length - 10; s += 5) { const double g = (profileAt(pp, &e.heights, s + 10).y - profileAt(pp, &e.heights, s - 10).y) / 20; auto it = by.find(e.name); if (it == by.end() || std::fabs(g) > std::fabs(it->second.g)) by[e.name] = {&e, s, g}; } }
    int i = 0; for (auto& q : by) if (std::fabs(q.second.g) >= least && i++ % of == part) { const X& X_ = q.second; const int id = (int)streets.size(); streets.push_back(q.first);
      for (int w = 0; w < 4 * seeds; w++) { const bool down = w & 1, fast = w & 2; const int seed = w / 4; std::mt19937 rnd(seed * 977 + id * 31 + w); const double back = 25 + rnd() % 30, L = X_.e->length; const bool rev = (X_.g < 0) != down; const double s = std::clamp(rev ? X_.s + back : X_.s - back, 2., L - 2);   // (a run-up before the steepest piece)
        c.watts = fast ? 700 : 160; c.nav->placeAt({X_.e->id, s, rev}); c.frame->clearRoute(); c.stream(c.nav->at()); c.rider->place(); c.rider->cam.set = false; double go = fast ? (down ? 20 : 9) : down ? 9 : 4; const double push = (seed % 3 - 1) * .12;
        for (int k = 0; k < 60 * 14; k++) { const auto& o = c.step(1. / 60); auto& r = *c.rider; if (k == 2) r.v = go; if (seed && k > 40 && k % 240 < 30) { r.steer = push; r.touch(); } else r.steer = 0;   // (some seeds leave the middle of the lane)
          if (k < 5 || k % 2) continue; const auto t = c.cd.tileOf(r.x, r.z); want.insert({t.first, t.second}); const auto t2 = c.cd.tileOf(o.eye.x, o.eye.z); want.insert({t2.first, t2.second}); seen.push_back({(float)r.x, (float)r.z, (float)r.yF, (float)r.yR, (float)r.heading, (float)o.eye.x, (float)o.eye.y, (float)o.eye.z, (float)r.v, (float)X_.g, id, down, fast, r.air, c.nav->edge().id == X_.e->id}); } } } }
  std::printf("%s part %d of %d: %zu streets, %zu looks, %zu tiles\n", name.c_str(), part, of, streets.size(), seen.size(), want.size()); std::fflush(stdout);
  Tally S[] = {{"wheel under the drawn ground", .05}, {"wheel under it by more than the lift (.15)", .15}, {"wheel over it, not in the air", .15}, {"camera under the drawn ground", 0}, {"camera less than .4 over it", 0}};
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); std::set<std::pair<int, int>> avail, in; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  std::map<std::pair<int, int>, std::vector<uint32_t>> wheels, eyes; for (uint32_t i = 0; i < seen.size(); i++) { const auto& s = seen[i]; const auto a = cd.tileOf(s.x, s.z), b = cd.tileOf(s.ex, s.ez); wheels[{a.first, a.second}].push_back(i); eyes[{b.first, b.second}].push_back(i); }
  for (auto& k : want) { if (!avail.count(k)) continue; std::vector<std::pair<int, int>> need; for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) if (avail.count({k.first + a, k.second + b}) && in.insert({k.first + a, k.second + b}).second) need.push_back({k.first + a, k.second + b});
    for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); }
    FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(k.first, k.second), F, &err); conform::tile(tb, city); Tris look, each[NCLS]; const bool tr = only && std::getenv("TRACE"); for (const TileMesh& m : tb.meshes) { int c = clsOf(m); if (c < 0 && m.mat != "occluder" && (m.name.rfind("flatroad:", 0) == 0 || m.name.rfind("lidroad:", 0) == 0)) c = BASE; if (c >= 0 && c != MARK) { look.add(m.b, LIFT[c]); if (tr) each[c].add(m.b, LIFT[c]); } }
    const auto over = [&](double x, double z, double y, double up, double down) {   // the drawn ground nearest a wheel or an eye: the highest from `down` below it to `up` above
      double best = NAN; auto it = look.at.find(Tris::key((int)std::floor(x / Tris::C), (int)std::floor(z / Tris::C))); if (it == look.at.end()) return best;
      for (uint32_t i : it->second) { const auto& t = look.tri[i]; const double d = (double)(t[3] - t[0]) * (t[8] - t[2]) - (double)(t[5] - t[2]) * (t[6] - t[0]); if (std::fabs(d) < 1e-6) continue; const double u = ((x - t[0]) * (t[8] - t[2]) - (z - t[2]) * (t[6] - t[0])) / d, v = ((double)(t[3] - t[0]) * (z - t[2]) - (double)(t[5] - t[2]) * (x - t[0])) / d; if (u < -1e-4 || v < -1e-4 || u + v > 1.0001) continue; const double q = t[1] + u * (t[4] - t[1]) + v * (t[7] - t[1]); if (q > y + up || q < y - down) continue; if (!(best >= q)) best = q; }
      return best; };
    for (uint32_t i : wheels[k]) { const Seen& s = seen[i]; for (int w = 0; w < 2; w++) { const double q = w ? -.51 : .51, x = s.x + std::sin(s.h) * q, z = s.z + std::cos(s.h) * q, y = w ? s.yR : s.yF, d = over(x, z, y, 2.5, 3) - y; if (std::floor(x / T) != k.first || std::floor(z / T) != k.second) continue; S[0].add(d, s, streets[s.street]); S[1].add(d, s, streets[s.street]); if (!s.air) S[2].add(-d, s, streets[s.street]); if (tr) std::printf("  T base %+.2f road %+.2f corr %+.2f walk %+.2f | %s %d%d %.2f,%.2f wheel %d y %.2f drawn %+.2f ground %+.2f v %.1f\n", each[BASE].y(x, z, y) - y, each[ROAD].y(x, z, y) - y, each[CORR].y(x, z, y) - y, each[WALK].y(x, z, y) - y, streets[s.street].c_str(), s.down, s.fast, x, z, w, y, d, city.terrain->heightAt(x, z) - y, s.v); } }
    for (uint32_t i : eyes[k]) { const Seen& s = seen[i]; const double d = over(s.ex, s.ez, s.ey, 3, 6) - s.ey; S[3].add(d, s, streets[s.street]); S[4].add(d + .4, s, streets[s.street]); } }
  for (auto& s : S) s.print(); return 0;
}
