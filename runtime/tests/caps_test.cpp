// Compares geo:: caps with the golden JS output written by runtime/golden/caps.ts.
//   clang++ -std=c++17 -O2 -Iruntime/base -Iruntime/geo runtime/tests/caps_test.cpp -o runtime/build/caps_test && runtime/build/caps_test runtime/golden/out/caps.txt
// Streams are compared in order: counts and indices exact, floats within EPS (tunable). Prints one line per failing case
// (first FAIL_SHOW only) and a summary; exit code 1 on any failure.
// The golden in git is a sample of the cases (the whole old output was compared once; it is not in git).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "mesh_builder.hpp"

static const double EPS = 1e-9;  // in-order stream tolerance; JS and C++ do the same double ops, so expect exact
static const int FAIL_SHOW = 10;

template <class T> static std::vector<T> readStream(std::istringstream& in) {
  std::string tag; size_t n; in >> tag >> n;
  std::vector<T> v(n);
  for (size_t i = 0; i < n; i++) { std::string s; in >> s; v[i] = (T)std::strtod(s.c_str(), nullptr); }
  return v;
}

static double maxDiff(const std::vector<double>& a, const std::vector<double>& b) {
  if (a.size() != b.size()) return INFINITY;
  double m = 0;
  for (size_t i = 0; i < a.size(); i++) m = std::max(m, std::fabs(a[i] - b[i]));
  return m;
}

int main(int argc, char** argv) {
  std::ifstream f(argc > 1 ? argv[1] : "runtime/tests/golden/caps.txt");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  std::string line;
  int cases = 0, fails = 0;
  double worst = 0;
  while (std::getline(f, line)) {
    if (line.rfind("case ", 0) != 0) continue;
    std::istringstream h(line);
    std::string tag, fn; int nr; double y, r, g, b, kind, uvs, maxEdge;
    h >> tag >> fn >> nr >> y >> r >> g >> b >> kind >> uvs >> maxEdge;
    std::vector<geo::Ring> rings(nr);
    for (int k = 0; k < nr; k++) {
      std::getline(f, line); std::istringstream in(line);
      std::string t; size_t n; in >> t >> n;
      rings[k].resize(n);
      for (size_t i = 0; i < n; i++) { std::string sx, sz; in >> sx >> sz; rings[k][i] = {std::strtod(sx.c_str(), nullptr), std::strtod(sz.c_str(), nullptr)}; }
    }
    std::vector<double> exp[4]; std::vector<uint32_t> expI;
    for (int k = 0; k < 4; k++) { std::getline(f, line); std::istringstream in(line); exp[k] = readStream<double>(in); }
    { std::getline(f, line); std::istringstream in(line); expI = readStream<uint32_t>(in); }

    geo::MeshBuilder out;
    if (fn == "cap") geo::capPolygon(out, rings[0], y, {r, g, b}, kind, uvs);
    else geo::capPolygonWithHoles(out, rings, y, {r, g, b}, kind, uvs, maxEdge);
    const double d = std::max({maxDiff(out.positions, exp[0]), maxDiff(out.normals, exp[1]), maxDiff(out.uvs, exp[2]), maxDiff(out.colors, exp[3])});
    const bool idxOk = out.indices == expI;
    cases++;
    if (d <= EPS && idxOk) { worst = std::max(worst, d); continue; }
    if (fails++ < FAIL_SHOW)
      std::printf("FAIL case %d %s rings=%d maxEdge=%g: verts %zu/%zu tris %zu/%zu maxdiff %g indices %s\n", cases, fn.c_str(), nr, maxEdge,
                  out.vertexCount(), exp[0].size() / 3, out.indices.size() / 3, expI.size() / 3, d, idxOk ? "ok" : "differ");
  }
  std::printf("%d cases, %d failed, worst passing diff %g\n", cases, fails, worst);
  return fails ? 1 : 0;
}
