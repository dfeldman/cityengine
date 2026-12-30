// words/words.hpp — every word the city shows, in the language spoken there: public/cities/<city>/post/words.json, made by
// `runtime/tools/postbake.py CITY language` from runtime/data/languages/<lang> and runtime/data/cities/<city>/words.
// Which language it is must not be asked by code: a new subject is a small header here, one member and one parse line below.
#pragma once
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include "datafs.hpp"
#include "json.hpp"
#include "post_files.hpp"
#include "shop_labels.hpp"
#include "shop_names.hpp"
#include "street_words.hpp"
#include "thing_words.hpp"

namespace geo {
namespace words {

/** upright: the letters of a sign stand one below the other */
struct Writing { bool upright = false; std::string script = "latin"; };

/** which sets of pictures have the words in them (pictures.json); empty: none */
struct Pictures { std::string posters, boards, graffiti, vans, magazines, magazinesRound; };

struct Words {
  std::string language;                                  // to show and to log, not to compare
  Writing writing;
  ShopNames shopNames;
  Grid grid;
  Invented invented;
  std::map<std::string, Invented> quarterInvented;       // by the profile's shopDistricts lang, and "wharf"
  ShopLabels shopLabels;
  SignWords signWords;
  WindowWords window;
  VehicleWords vehicles;
  StreetWords streets;
  ThingWords things;
  Shouts shouts;
  Pictures pictures;
};
using WordsPtr = std::shared_ptr<const Words>;

inline Words parse(const Json& j) {
  Words w;
  take(j, "language", w.language);
  w.writing.upright = j["writing"]["direction"].s == "upright";
  take(j["writing"], "script", w.writing.script);
  parse(w.shopNames, j["shopNames"], j["quarters"]);
  parse(w.grid, j["shopGrid"]);
  parse(w.invented, j["shopInvented"]);
  for (const auto& [name, q] : j["quarterInvented"].o) parse(w.quarterInvented[name], q);
  parse(w.shopLabels, j["shopLabels"]);
  parse(w.signWords, j["signWords"]);
  parse(w.window, j["windowWords"]);
  parse(w.vehicles, j["vehicleWords"]);
  parse(w.streets, j["streetWords"]);
  parse(w.things, j["thingWords"]);
  parse(w.things.rooms, j["roomNames"]);
  parse(w.shouts, j["shouts"]);
  const Json& p = j["pictures"];
  take(p, "posters", w.pictures.posters); take(p, "boards", w.pictures.boards);
  take(p, "graffiti", w.pictures.graffiti); take(p, "vans", w.pictures.vans);
  take(p, "magazines", w.pictures.magazines); take(p, "magazinesRound", w.pictures.magazinesRound);
  return w;
}

inline std::string pathOf(const std::string& root, const std::string& city) { return postfiles::path(root, city, "words.json"); }

/** without the file (or with a broken one) there are no words: signs stay empty, and the log says so once */
inline Words read(const std::string& root, const std::string& city) {
  const std::string path = pathOf(root, city);
  std::string text;
  if (!datafs::read(path, text)) {
    std::fprintf(stderr, "[words] no %s: no made-up names (make it with runtime/tools/postbake.py)\n", path.c_str());
    return {};
  }
  try { return parse(Json::parse(text)); }
  catch (const std::exception& e) {
    std::fprintf(stderr, "[words] %s does not parse: %s\n", path.c_str(), e.what());
    return {};
  }
}

/** the city's words, shared by all who hold them */
inline WordsPtr load(const std::string& root, const std::string& city) {
  static std::mutex lock;
  static std::string heldPath;
  static std::weak_ptr<const Words> held;
  std::lock_guard<std::mutex> guard(lock);
  const std::string path = pathOf(root, city);
  if (path == heldPath) if (WordsPtr w = held.lock()) return w;
  WordsPtr w = std::make_shared<const Words>(read(root, city));
  heldPath = path;
  held = w;
  speak(w->things);
  return w;
}

/** no words at all: what a city object holds before it is set up */
inline WordsPtr none() {
  static const WordsPtr w = std::make_shared<const Words>();
  return w;
}

}  // namespace words
}  // namespace geo
