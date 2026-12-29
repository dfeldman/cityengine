// The list of plazas, holes, decks and tunnels (geo/surfaces): the query on made-up surfaces, then each city's own file.
#include <cstdio>
#include "surfaces/plaza.hpp"
using namespace geo::surfaces;

static int bad = 0;
static void expect(bool ok, const char* what) { if (!ok) { bad++; std::printf("FAIL %s\n", what); } }

static Surface square(Kind k, double r, double y) {
  Surface s; s.kind = k; s.a = y; const float q = (float)r; s.rings = {{-q, -q, q, -q, q, q, -q, q}}; return s;
}

int main() {
  Surfaces all;
  Surface deck = square(Kind::Deck, 10, 8), tube, hole = square(Kind::Hole, 5, -4);
  deck.thick = 1; hole.x = 40;
  tube.kind = Kind::Tunnel; tube.ribbon = true; tube.half = 4; tube.clear = 5; tube.rings = {{-60, 0, 30, 0}}; tube.heights = {-10, -10};
  all.add(deck); all.add(tube); all.add(hole);
  Stand s = all.at(0, 0, 0, 0);
  expect(s.ok && s.y == 0 && !s.what && s.over == 7, "under the deck one stands on the ground, the deck overhead");
  s = all.at(0, 0, 8, 0);
  expect(s.ok && s.y == 8 && s.kind == Kind::Deck && s.over > 1e8, "on the deck");
  s = all.at(0, 0, -10, 0);
  expect(s.ok && s.y == -10 && s.kind == Kind::Tunnel && s.over == -5, "in the tunnel, its ceiling overhead");
  s = all.at(40, 0, 0, 0);
  expect(s.ok && s.y == -4 && s.kind == Kind::Hole, "in the hole one falls to its floor");
  expect(all.cutsGround(40, 0, 0) && !all.cutsGround(0, 0, 0) && all.cutsGround(-50, 0, -7), "holes and mouths cut the ground, a deep tunnel does not");
  Surface plaza = square(Kind::Plaza, 10, 1); plaza.box();
  expect(plaza.outside(0, 0, 3) == 0 && std::fabs(plaza.outside(12, 0, 3) - 2) < 1e-9 && plaza.outside(20, 0, 3) == 3, "the way out of a polygon");
  for (const char* city : {"paris-centre", "san-francisco"}) {
    const auto f = open(std::string("public/cities/") + city + "/v3/");
    int n[4] = {}, broken = 0;
    for (uint32_t i = 0; i < f->size(); i++) if (auto q = f->read(i)) n[(int)q->kind & 3]++; else broken++;
    std::printf("%s: %d plazas, %d holes, %d decks, %d tunnels\n", city, n[0], n[1], n[2], n[3]);
    expect(!broken, "every record can be read");
  }
  std::printf(bad ? "surfaces: %d failed\n" : "surfaces: ok\n", bad);
  return bad != 0;
}
