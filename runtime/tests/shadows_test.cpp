// Compares geo::shadows (shadows.hpp) with the golden JS output of runtime/golden/shadows.ts. EPS 0: every stream bit-exact, in order.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/shadows_test.cpp -o runtime/build/shadows_test && runtime/build/shadows_test [runtime/golden/out/shadows.txt]
// The golden in git is a sample of the cases (the whole old output was compared once; it is not in git).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "shadows.hpp"

static const double EPS = 0;
template <class T> static std::vector<T> readStream(const std::string& line) {
  std::istringstream in(line); std::string tag; size_t n; in >> tag >> n;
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
// returns the max diff of one builder against its five golden lines (INFINITY when the index stream differs)
static double cmp(std::ifstream& f, const geo::MeshBuilder& m) {
  std::string l[5]; for (auto& s : l) std::getline(f, s);
  double d = std::max({maxDiff(m.positions, readStream<double>(l[0])), maxDiff(m.normals, readStream<double>(l[1])), maxDiff(m.uvs, readStream<double>(l[2])), maxDiff(m.colors, readStream<double>(l[3]))});
  if (m.indices != readStream<uint32_t>(l[4])) d = INFINITY;
  return d;
}
int main(int argc, char** argv) {
  std::ifstream f(argc > 1 ? argv[1] : "runtime/tests/golden/shadows.txt");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  std::string line; int cases = 0, fails = 0, offFails = 0; double worst = 0;
  while (std::getline(f, line)) {
    if (line.rfind("case ", 0) != 0) continue;
    std::istringstream h(line); std::string tag; int soft; size_t n; double height, sx, sy, sz, ox, oz, y;
    h >> tag >> soft >> n >> height >> sx >> sy >> sz >> ox >> oz >> y;
    std::getline(f, line); std::istringstream in(line); std::string t; size_t rn; in >> t >> rn;
    geo::Ring ring(rn);
    for (size_t i = 0; i < rn; i++) { std::string a, b; in >> a >> b; ring[i] = {std::strtod(a.c_str(), nullptr), std::strtod(b.c_str(), nullptr)}; }
    const geo::shadows::XZv off = geo::shadows::shadowOffset(sx, sy, sz);
    const bool offOk = off.x == ox && off.z == oz;
    geo::MeshBuilder out, sk;
    geo::shadows::addShadow(out, ring, height, off, y, soft ? &sk : nullptr);
    double d = cmp(f, out);
    if (soft) d = std::max(d, cmp(f, sk));
    cases++; if (!offOk) offFails++;
    if (d <= EPS && offOk) { worst = std::max(worst, d); continue; }
    if (fails++ < 10) std::printf("FAIL case %d soft=%d n=%zu h=%g: maxdiff %g offsetOk=%d\n", cases, soft, n, height, d, (int)offOk);
  }
  std::printf("%d cases, %d failed (offset %d), worst passing diff %g\n", cases, fails, offFails, worst);
  return fails ? 1 : 0;
}
