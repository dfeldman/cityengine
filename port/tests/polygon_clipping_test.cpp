// polygon_clipping_test: port/geo/polygon_clipping.hpp vs npm polygon-clipping, case by case, bitwise (ring order, start
// vertex, winding, every coordinate). Golden: npx vite-node port/golden/polygon-clipping.ts -> port/golden/out/polygon_clipping.txt
// Argv: [golden path]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include "polygon_clipping.hpp"

using geo::pc::MultiPolygon;

static bool readGeom(std::istringstream& in, MultiPolygon& m) {
  long np;
  if (!(in >> np)) return false;
  m.assign(np, {});
  for (auto& p : m) {
    long nr;
    in >> nr;
    p.assign(nr, {});
    for (auto& r : p) {
      long n;
      in >> n;
      r.assign(n, {});
      for (auto& q : r) {
        std::string a, b;
        in >> a >> b;
        q = {std::strtod(a.c_str(), nullptr), std::strtod(b.c_str(), nullptr)};
      }
    }
  }
  return true;
}

static bool same(const MultiPolygon& a, const MultiPolygon& b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++) {
    if (a[i].size() != b[i].size()) return false;
    for (size_t j = 0; j < a[i].size(); j++) {
      if (a[i][j].size() != b[i][j].size()) return false;
      for (size_t k = 0; k < a[i][j].size(); k++)
        if (std::memcmp(&a[i][j][k], &b[i][j][k], sizeof(double) * 2) != 0) return false;
    }
  }
  return true;
}

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "port/golden/out/polygon_clipping.txt";
  std::ifstream f(path);
  if (!f) {
    printf("FAIL cannot open %s (run npx vite-node port/golden/polygon-clipping.ts)\n", path);
    return 1;
  }
  std::string line;
  int n = 0, ok = 0, failed = 0;
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    n++;
    std::istringstream in(line);
    std::string op;
    int ng;
    in >> op >> ng;
    std::vector<MultiPolygon> geoms(ng);
    for (auto& g : geoms) readGeom(in, g);
    std::string eq;
    in >> eq;
    std::string rest;
    std::getline(in, rest);
    const bool wantErr = rest.find("ERR") != std::string::npos;
    MultiPolygon want;
    if (!wantErr) {
      std::istringstream rin(rest);
      readGeom(rin, want);
    }
    std::vector<MultiPolygon> more(geoms.begin() + 1, geoms.end());
    MultiPolygon got;
    bool err = false;
    try {
      if (op == "union") got = geo::pc::union_(geoms[0], more);
      else if (op == "intersection") got = geo::pc::intersection(geoms[0], more);
      else if (op == "difference") got = geo::pc::difference(geoms[0], more);
      else got = geo::pc::xor_(geoms[0], more);
    } catch (const std::exception&) {
      err = true;
    }
    const bool good = err == wantErr && (err || same(got, want));
    if (good) {
      ok++;
    } else {
      failed++;
      if (failed <= 5) {
        printf("  case %d %s: %s; got %zu polys, want %zu\n", n, op.c_str(), err ? "threw" : wantErr ? "JS threw" : "differs",
               got.size(), want.size());
      }
    }
  }
  printf("polygon_clipping: %d/%d cases match, %d failed\n", ok, n, failed);
  return failed ? 1 : 0;
}
