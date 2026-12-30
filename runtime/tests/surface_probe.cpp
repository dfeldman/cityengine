// surface_probe — what makes the ground at a place: bare, with the streets, with the plazas, the plane, the metres to the next kerb, and
// the standing answer of the list.   ENGINE_REPO=$PWD runtime/bin/surface_probe CITY LAT,LON [DX,DZ [STEPS]]: a row of places DX, DZ apart
#include <cstdio>
#include <cstdlib>
#include "city_data.hpp"
using namespace geo;

int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO"), name = argv[1];
  double lat, lon, dx = 2, dz = 0; std::sscanf(argv[2], "%lf,%lf", &lat, &lon);
  if (argc > 3) std::sscanf(argv[3], "%lf,%lf", &dx, &dz);
  const int steps = argc > 4 ? std::atoi(argv[4]) : 12;
  const_cast<bool&>(surfaces::PLAZAS) = false;
  CityData cd; cd.setup(root, name);
  const Point p = cd.proj->toLocal({lat, lon}); const int tx = (int)std::floor(p.x / cd.TILE), tz = (int)std::floor(p.z / cd.TILE);
  cd.ingest(cd.readAll(tx, tz, 1));
  surfaces::Surfaces all(surfaces::open(root + "/public/cities/" + name + "/v3/"));
  std::printf("%8s %8s %7s %7s %7s %7s %5s %6s  %s\n", "x", "z", "bare", "ground", "plaza", "plane", "kerb", "out", "surface");
  for (int i = 0; i < steps; i++) {
    const double x = p.x + dx * i, z = p.z + dz * i, h = cd.heightAt(x, z);
    std::printf("%8.1f %8.1f %7.2f %7.2f %7.2f", x, z, cd.terrain->rawHeightAt(x, z), h, surfaces::plazaGround(all, x, z, h));
    const char* gap = "";
    for (const auto& s : all.near(x, z)) if (s->kind == surfaces::Kind::Plaza && s->near(x, z, 2) && s->outside(x, z, 2) < 2)
      std::printf("%s %7.2f %5.2f %6.2f  %lld", gap, s->plane(x, z), [&] { surfaces::Kerb k; surfaces::kerb(*s, x, z, k); return std::min(k.d, 99.); }(), s->outside(x, z, 2), (long long)s->id), gap = " |";
    const auto st = all.at(x, z, h, h); if (st.what) std::printf("  stands on kind %d at %.2f", (int)st.kind, st.y);
    std::printf("\n");
  }
}
