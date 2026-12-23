// flicker_check CITY [EVERY=k PART=i] [lat,lon,radius] — faces of houses that fight for one place: how many square metres of overlap within 12 mm, before geo/apart.hpp and after, and what it costs.
//   tools/ml1.sh build flicker_check ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce EVERY=5 nice -n 15 bin/flicker_check paris-centre'        (landmarks: lm_audit with GP_FLICKERLOG=1)
#include <chrono>
#include <cstdio>
#include <random>
#include "mesh_builder.hpp"
#include "city_buildings.hpp"
#include "tile_full.hpp"
using namespace geo;
/** two planes `gap` apart, far from the middle of the map, seen from D metres: the depth the graphics card keeps (float, reversed, near .05, far 4000), each from its own triangle. The share drawn in the wrong order */
static double wrongAt(double D, double gap, int N = 200000) {
  std::mt19937 g(7); std::uniform_real_distribution<double> U(-1, 1); long bad = 0, all = 0; const float zn = .05f, zf = 4000;
  for (int i = 0; i < N; i++) {
    const double yaw = U(g) * M_PI, pit = U(g) * .3, fx = std::sin(yaw) * std::cos(pit), fy = std::sin(pit), fz = std::cos(yaw) * std::cos(pit), P[3] = {U(g) * 9000, 60 + U(g) * 50, U(g) * 9000}, eye[3] = {P[0] - fx * D, P[1] - fy * D, P[2] - fz * D};
    double n[3] = {U(g), U(g), U(g)}; const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (l < .1) continue; double c = 0; for (int k = 0; k < 3; k++) n[k] /= l; c = -(n[0] * fx + n[1] * fy + n[2] * fz); if (c < 0) { for (double& v : n) v = -v; c = -c; } if (c < .03) continue;   // (seen flatter than two degrees: a line)
    const float V[4] = {(float)fx, (float)fy, (float)fz, (float)-(float)((float)fx * (float)eye[0] + (float)fy * (float)eye[1] + (float)fz * (float)eye[2])}; float z[2];
    for (int s = 0; s < 2; s++) { double a[3] = {n[1], -n[0], 0}; double al = std::hypot(a[0], a[1]); if (al < .05) { a[0] = 1; a[1] = 0; a[2] = -n[0] / n[2]; al = std::hypot(1, a[2]); } for (double& v : a) v /= al; const double b[3] = {n[1] * a[2] - n[2] * a[1], n[2] * a[0] - n[0] * a[2], n[0] * a[1] - n[1] * a[0]};
      // where the ray through the middle meets the plane, and a triangle about it
      const double t = s ? -gap / c : 0; double iz = 0, w3[3] = {.2 + .3 * std::fabs(U(g)), .25, 0}; w3[2] = 1 - w3[0] - w3[1]; double q[3][2] = {{U(g) * 4 + 5, U(g) * 4}, {U(g) * 4 - 5, U(g) * 4 + 5}, {0, 0}}; for (int k = 0; k < 2; k++) q[2][k] = -(w3[0] * q[0][k] + w3[1] * q[1][k]) / w3[2];
      double W = 0; for (int v = 0; v < 3; v++) { float p[3]; for (int k = 0; k < 3; k++) p[k] = (float)(P[k] + (k == 0 ? fx : k == 1 ? fy : fz) * t + a[k] * q[v][0] + b[k] * q[v][1]); const float d = V[0] * p[0] + V[1] * p[1] + V[2] * p[2] + V[3]; const float cz = -(zn / (zf - zn)) * d + zf * zn / (zf - zn); const double bw = w3[v]; W += bw * d; iz += bw * cz; }   // (z / w is flat across the screen: weights over w come to this)
      z[s] = (float)(iz / W); }
    all++; bad += !(z[1] > z[0]); }
  return (double)bad / all;
}
int main(int argc, char** argv) {
  if (argc > 1 && std::string(argv[1]) == "far") { for (double D : {10., 100., 300., 600., 1500.}) { std::printf("%5.0f m:", D); for (double gap : {.001, .004, apart::GAP, apart::STEP}) std::printf("  %2.0f mm %.3f %% wrong", gap * 1000, 100 * wrongAt(D, gap)); std::printf("\n"); } return 0; }
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO"); CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); loadHandLooks(cityReadFile(root + "/src/city/paris-looks.json")); setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}); std::vector<std::pair<int, int>> all; for (const Json& t : cd.index["tiles"].a) all.push_back({(int)t["tx"].n, (int)t["ty"].n}); cd.ingest(cd.readSome(all));
  const double la0 = cd.index["origin"]["lat"].n, lo0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(la0 * M_PI / 180); const int every = std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : 1, part = std::getenv("PART") ? std::atoi(std::getenv("PART")) : 0;
  double b2 = 0, a2 = 0, ms = 0, most = 0, build = 0; long bp = 0, ap = 0, tiles = 0, gone = 0, moved = 0, faces = 0; std::vector<std::pair<double, std::string>> was, left; int i = 0;
  for (auto& kv : cd.buildingsIn) { if (i++ % every != part) continue; BuildingsEnv env; env.city = &cd; env.galleries = true; std::map<std::string, MeshBuilder> by; const auto now = [] { return std::chrono::steady_clock::now(); }; const auto took = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    env.off.insert("apart"); const auto t0 = now(); try { buildingsStep(env, kv.first, by, {}, [](const BuildingCall&, const std::exception& e) { static int n = 0; if (n++ < 2) std::printf("threw %s\n", e.what()); }); } catch (...) { continue; } const auto t1 = now(); const apart::Count c = apart::houses(by); const auto t2 = now(); const apart::Count d = apart::houses(by, true);
    const auto ll = [&](const apart::Count& c) { char b[96]; std::snprintf(b, 96, "%.5f,%.5f up %.1f  %.2f m2 of %.1f", la0 + c.at[2] / KZ, lo0 + c.at[0] / KX, c.at[1], c.worst, c.fights); return std::string(b); };
    tiles++; build += took(t0, t1); ms += took(t1, t2); most = std::max(most, took(t1, t2)); b2 += c.fights; bp += c.pairs; a2 += d.fights; ap += d.pairs; gone += c.gone; moved += c.moved; faces += c.faces; if (c.fights > 1) was.push_back({c.fights, ll(c)}); if (d.fights > .2) left.push_back({d.fights, ll(d)}); }
  std::printf("%s: %ld tiles, %ld faces: fights %.1f m2 in %ld pairs, now %.1f m2 in %ld; %ld faces gone, %ld stepped out; %.1f ms a tile (most %.0f; the build %.0f)\n", name.c_str(), tiles, faces, b2, bp, a2, ap, gone, moved, ms / std::max(1L, tiles), most, build / std::max(1L, tiles));
  std::sort(was.rbegin(), was.rend()); std::sort(left.rbegin(), left.rend()); for (size_t k = 0; k < std::min<size_t>(10, was.size()); k++) std::printf("  was  %s\n", was[k].second.c_str()); for (size_t k = 0; k < std::min<size_t>(8, left.size()); k++) std::printf("  left %s\n", left[k].second.c_str());
}
