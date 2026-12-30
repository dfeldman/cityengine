// roof_posts_test: where a roof's posts stand (geo/roof_posts.hpp), and that such a post is wide enough for its walls to be drawn.
#include <cstdio>
#include "city_data.hpp"
#include "city_buildings.hpp"
using namespace geo;
static int bad = 0;
static void expect(bool ok, const char* what) { if (!ok) { bad++; std::printf("FAIL %s\n", what); } }
int main() {
  using roof_posts::At; const std::vector<At> roof{{0, 0}, {20, 0}, {20, 8}, {0, 8}}, other(roof.rbegin(), roof.rend());
  const auto none = [](double, double) { return false; }; const auto all = roof_posts::posts(roof, none);
  expect(all.size() == 8, "eight posts round 20 x 8 m: four a long side, the corners shared"); expect(roof_posts::posts(other, none).size() == all.size(), "the same either way round");
  for (const At& q : all) expect(roof_posts::inside(roof, q.x, q.z), "every post under the roof");
  for (const At& q : roof_posts::posts(roof, [](double x, double) { return x > 5 && x < 15; })) expect(q.x <= 5 || q.x >= 15, "none where it is taken");
  PackedBuilding b; b.height = 6; b.minHeight = 5.5; expect(!roof_posts::isRoof(b), "off in the code: the goldens are the browser game's");
  expect(2 * roof_posts::HALF > LEAST_WALL, "a post is wide enough to be drawn");
  std::string s = "mansard"; double h = 4; roof_posts::shape(s, h); expect(s == "flat" && h == 0, "no storey under a shelter's roof");
  std::printf("roof_posts: %zu posts, %d wrong\n", all.size(), bad); return bad ? 1 : 0;
}
