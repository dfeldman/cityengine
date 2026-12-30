// The words of a city (geo/words/): both cities have theirs, and a city takes another language without any change in code:
// San Francisco in French and Paris in English are made for the test (tools/postbake/language.py) and every shop name is
// looked up in the lists it must come from.
//   words_test        (from the repository root, after runtime/tools/postbake.py all language)
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "furniture_fine.hpp"
#include "shop_names.hpp"
using namespace geo;

static int bad = 0, n = 0;
static void expect(bool ok, const std::string& what) { n++; if (!ok && ++bad < 20) std::printf("FAIL %s\n", what.c_str()); }

static bool family(const words::Words& W, const std::string& name) {
  for (const auto& who : W.shopNames.people) if (name.find(who) != std::string::npos) return true;
  return false;
}

/** names for the unknown fronts of a street grid: how many are of W's own lists, and no two alike within a tile */
static void street(const words::Words& W, const words::Words& other, const std::string& what) {
  const auto mine = shop_names::kindsOfNames(W.shopNames), theirs = shop_names::kindsOfNames(other.shopNames);
  int named = 0, listed = 0, foreign = 0;
  for (int tile = 0; tile < 16; tile++) {
    shop_names::Namer names(W, tile % 4, tile / 4);
    std::set<std::string> seen;
    for (int i = 0; i < 60; i++) {
      const auto& kinds = W.shopLabels.unknown;
      const words::Unknown& u = kinds[(size_t)i % kinds.size()];
      const std::string& label = u.labels[(size_t)(i / (int)kinds.size()) % u.labels.size()];
      const double x = tile % 4 * 200 + i % 10 * 20, z = tile / 4 * 200 + i / 10 * 30;
      const std::string name = names.at(W.grid.lat - z / 111000, W.grid.lon + x / 80000, x, z, u.trade, label, 7).text;
      named++; listed += mine.count(name) > 0 || family(W, name); foreign += theirs.count(name) > 0 && !mine.count(name);
      expect(!name.empty() && name.find_first_of("%@#") == std::string::npos, what + ": not filled: " + name);
      expect(name == label || seen.insert(name).second, what + ": twice in a tile: " + name);
    }
  }
  std::printf("%s: %d names, %d from its lists, %d from the other language's; to let: %s; %s1950\n", what.c_str(), named, listed, foreign,
              W.shopLabels.toLet.c_str(), W.signWords.since.c_str());
  expect(listed > named * 0.8, what + ": names not from its own lists");
  expect(foreign == 0, what + ": names of the other language");
}

int main() {
  expect(!words::Words().shopLabels.unknown.empty(), "a language without labels still has a shop to draw");
  const auto paris = words::load(".", "paris-centre"), sf = words::load(".", "san-francisco");
  expect(paris->language == "fr" && !paris->shopNames.byPattern && paris->invented.trades.size() == 32, "Paris: French");
  expect(sf->language == "en" && sf->shopNames.byPattern && sf->quarterInvented.count("wharf") && sf->quarterInvented.count("zh"), "San Francisco: English, its quarters");
  expect(sf->shopNames.quarters.size() == 8 && !paris->writing.upright, "eight quarters; signs run across");
  expect(words::load(".", "no-such-city")->shopNames.trades.empty(), "a city without words has none");

  const std::string trial = "runtime/build/words-trial", make = "python3 runtime/tools/postbake/language.py ";
  expect(!std::system((make + "san-francisco fr " + trial + " && " + make + "paris-centre en " + trial).c_str()), "the trial words are made");
  const auto french = words::load(trial, "san-francisco"), english = words::load(trial, "paris-centre");
  street(*sf, *paris, "San Francisco");
  street(*paris, *sf, "Paris");
  street(*french, *sf, "San Francisco in French");
  street(*english, *paris, "Paris in English");
  for (const char* lang : {"ja", "zh"}) {   // the words on models: there, and in letters the models can draw (furniture_fine4.hpp strokes)
    expect(!std::system((make + "san-francisco " + lang + " " + trial + "-" + lang).c_str()), "the trial words are made");
    const auto w = words::load(trial + "-" + lang, "san-francisco");
    expect(w->things.of.count("taxi.roof") && w->things.of.count("van.mail") && w->vehicles.trades.size() == 8, std::string(lang) + ": words for taxis and vans");
    for (const char* file : {"thing-words"}) {   // (the language's own, which the models write in strokes; a city's words on its own models are its own affair)
      std::ifstream f(std::string("runtime/data/languages/") + lang + "/" + file + ".json"); std::stringstream text; text << f.rdbuf(); const Json j = Json::parse(text.str());
      for (const auto& [key, v] : j.o) { if (key == "_") continue; for (const std::string& t : v.type == Json::Str ? std::vector<std::string>{v.s} : [&] { std::vector<std::string> l; for (const Json& q : v.a) l.push_back(q.s); return l; }())
        for (const char c : t) expect(!std::isalnum((unsigned char)c) || *fine::strokes(c), std::string(lang) + ": no stroke for a letter of " + t); }
    }
  }
  std::printf("%s: %d checks, %d bad\n", bad ? "FAIL" : "ok", n, bad);
  return bad ? 1 : 0;
}
