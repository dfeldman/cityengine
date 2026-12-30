// The floors that landmarks lay over the ground (ride/roof_slabs.hpp): San Francisco has Salesforce Park on the roof of the Transit
// Center, some 20 m over the streets; Paris has no such floor, but
// the paved levels of its models, which must lie where the ways on them do (model_walks.hpp).
#include <cstdio>
#include "city_data.hpp"
#include "ride/roof_slabs.hpp"
using namespace geo;

static int bad = 0;
static void expect(bool ok, const char* what) { if (!ok) { bad++; std::printf("FAIL %s\n", what); } }

int main() {
  CityData sf, paris;
  sf.setup(".", "san-francisco");
  ride::CityFreeWorld a([&](double x, double z) { return sf.heightAt(x, z); }), b([](double, double) { return 0.0; });
  ride::roofSlabs(a, sf);
  const Point c = sf.proj->toLocal({game::TC_LAT, game::TC_LON});
  const double street = sf.heightAt(c.x, c.z);
  if (std::getenv("DUMP")) for (double y = 0; y < 40; y += 1) for (int i = -260; i <= 260; i += 3) for (int j = -260; j <= 260; j += 3) {   // every answer, to compare two versions
    double h = 0; ride::Footing f{}; const int q = a.slabAt(c.x + i, c.z + j, street + y, h, f); std::printf("%d %d %g %d %.3f %d %d\n", i, j, y, q, h, (int)f, (int)a.hard(c.x + i, street + y, c.z + j));
  }
  int over = 0;   // points of the park, on a grid round its middle, that carry a rider
  double low = 1e9, high = -1e9;
  for (int i = -20; i <= 20; i++) for (int j = -20; j <= 20; j++) {
    double y = 0; ride::Footing f;
    if (a.slabAt(c.x + i * 5, c.z + j * 5, street + 60, y, f) <= 0) continue;
    over++; low = std::min(low, y - street); high = std::max(high, y - street);
  }
  std::printf("Salesforce Park: %zu slabs, %d points carry, %.1f to %.1f m over the street\n", a.floors.added().size(), over, over ? low : 0, over ? high : 0);
  expect(!a.floors.empty() && over > 50, "San Francisco has the park on the roof");
  expect(low > 10 && high < 40, "the park is at roof height");
  paris.setup(".", "paris-centre");
  ride::roofSlabs(b, paris);
  const auto& walks = paris.profile->ground.modelWalks; const auto ways = ride::modelLevelAt(walks, *paris.proj);
  long on = 0, off = 0, higher = 0; double most = 0;
  for (auto& q : ride::modelWalkCircles(walks, *paris.proj)) for (double i = -q.r; i < q.r; i += 0.7) for (double j = -q.r; j < q.r; j += 0.7) {
    const auto y = ways(q.x + i, q.z + j); double h = 0; ride::Footing f; const bool got = b.slabAt(q.x + i, q.z + j, 1000, h, f) > 0;
    if (got != y.has_value()) { off++; continue; } if (!got) continue;
    on++; if (h > *y + 0.001) higher++, most = std::max(most, h - *y); else if (h < *y - 0.001) off++;
  }
  std::printf("models' levels in Paris: %zu decks, %ld places on them, %ld not where the ways lie, %ld where a second level is higher (%.2f m at most)\n", b.floors.added().size(), on, off, higher, most);
  expect(on > 100 && off <= on / 2000, "the levels of its models carry in Paris, at the height of the ways on them");
  std::printf("%s\n", bad ? "FAIL" : "ok");
  return bad ? 1 : 0;
}
