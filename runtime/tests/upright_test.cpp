// upright_test.cpp — signs written upright (geo/shop_upright.hpp): a Japanese shop gets a tall board with its characters one
// below the other, readable from both sides; the same shop in English does not.   run from the repository's root
#include <cstdio>
#include "../geo/city_buildings.hpp"
#include "../geo/shop_signs.hpp"

using namespace geo;
static int bad = 0;
static void expect(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); bad++; } }

int main() {
  const Json writing = Json::parse(cityReadFile("runtime/data/languages/ja/writing.json")), shops = Json::parse(cityReadFile("runtime/data/languages/ja/shop-invented.json"));
  expect(writing["direction"].s == "upright", "ja is upright");
  sign_scripts::where() = {".", "", true};
  expect(sign_scripts::lib().ok, "the page of characters");
  for (const Json& t : shops["trades"].a) for (const Json& n : shops["names"].a) {
    std::string w = t.a[0].s; w.replace(w.find('%'), 1, n.s);
    if (!sign_scripts::made(w)) { std::printf("FAIL no characters for %s\n", w.c_str()); bad++; }
  }
  shop_wish::Span s; s.t0 = 0; s.t1 = 5; s.head = 2.9; s.band = 3.6; s.top = 3.7; s.seed = 5; s.trade = "asian"; s.han = "宇治茶"; s.sign.shape = shop_wish::Sign::Board; s.sign.hw = 2; s.sign.hh = .3; s.sign.blade = true;
  // two walls that run opposite ways: read from the street the first corner of a character is always left of the second
  for (const double way : {1.0, -1.0}) {
    MeshBuilder m; sign_scripts::stack(m, s, 0, 0, way, 0, 0, 1, 0);
    expect(m.vertexCount() == 2 * 3 * 4, "three characters, two sides");
    if (m.vertexCount() != 24) continue;
    for (size_t q = 0; q < 6; q++) {
      const auto at = [&](size_t v, size_t c) { return (double)m.positions[(q * 4 + v) * 3 + c]; };
      const double nx = m.normals[q * 12], right = (at(1, 2) - at(0, 2)) * -nx;   // the reader looks along -n: right is up x n
      expect(right > 0, "not mirrored");
      expect(at(0, 1) > 2.3 && at(2, 1) < s.band + 0.6, "on the board");
      if (q % 3) expect(at(0, 1) < m.positions[((q - 1) * 4) * 3 + 1], "one below the other");
    }
  }
  Profile place; auto w = std::make_shared<words::Words>(); w->writing.upright = true; place.words = w;
  const letters::Glyphs none; MeshBuilder tall, flat; shop_signs::Rect a, b; const shop_signs::Place W{0, 0, 1, 0, 0, 1, 0, 0};
  expect(shop_signs::blade(tall, none, W, s, "Uji", place, 0, a), "a board"); w->writing.upright = false; shop_signs::blade(flat, none, W, s, "Uji", place, 0, b);
  expect(a.y1 - a.y0 > 1.2, "a tall one");
  std::printf(bad ? "%d failed\n" : "upright signs: ok\n", bad); return bad ? 1 : 0;
}
