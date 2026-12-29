// The numbers of a city's profile that no city changes yet: the count of parked cars and of warm clothes follows them.
//   values_test        (from the repository root)
#include <cstdio>
#include "avatarkit/spec.hpp"
#include "parking.hpp"
using namespace geo;

static int bad = 0;
static void near(const char* what, double got, double want, double off) {
  const bool ok = std::fabs(got - want) <= off;
  bad += !ok;
  std::printf("%s %s: %.2f, wanted %.2f\n", ok ? "ok  " : "FAIL", what, got, want);
}

/** of the kerb's stalls, four in five hold a car (city_roads.hpp) */
static double parked(double times) {
  int cars = 0, n = 5000;
  for (int id = 0; id < n; id++) { Stall s; s.id = id; s.occupied = id % 5 != 0; share(s, times); cars += s.occupied; }
  return (double)cars / n;
}

/** of those who are not at sport and wear no dress */
static double warm(const char* wardrobe, double share) {
  using namespace avatarkit;
  wardrobeFor(wardrobe);
  cityClothesState().warm = share;
  int coats = 0, n = 0;
  for (int i = 0; i < 4000; i++) {
    const double seed = 1000 + i * 7919.0;
    const AvatarSpec s = cityClothes(randomSpec(seed), seed, i);
    if (i % 10 < 2 || s.clothes[1].id == "kwnet_at_pantyhose01") continue;
    n++; coats += warmTop(s.clothes[0].id);
  }
  return (double)coats / n;
}

int main() {
  near("parked 1", parked(1), 0.8, 0.001);
  near("parked 0.5", parked(0.5), 0.4, 0.02);
  near("parked 2: every stall", parked(2), 1, 0.001);
  near("parked 0", parked(0), 0, 0.001);
  for (const char* w : {"layers", "everyday"}) {
    std::printf("%s by itself: %.2f\n", w, warm(w, -1));
    for (double s : {0.0, 0.5, 1.0}) near(w, warm(w, s), s, 0.03);
  }
  return bad ? 1 : 0;
}
