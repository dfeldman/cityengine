// tower_rows.hpp — landmarks that are only a row of numbers for tower(): runtime/data/landmarks/<set>.json, a set a quarter or city.
//
// index.json holds the names of every set (python3 runtime/tools/tower-rows-index.py writes it), so that "is there such a builder?" opens
// one small file; a set itself is read when the first landmark of it is built. A row is a TowerSpec (tower_spec_json.hpp) and may say:
//   "deckWays": true   ways and stairs cut through its foot (La Défense's deck), "domeImax": true the dome's place cut out
//   "canopy": {...}    no tower at all: a canopy on posts (paris_d3.hpp CanopyOpts)
#pragma once
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "../../base/datafs.hpp"
#include "paris_d3.hpp"
#include "sf_tower_row_signs.hpp"
#include "tower_spec_json.hpp"

namespace geo {
namespace tower_rows {

inline const char* const FOLDER = "runtime/data/landmarks/";

inline Json readJson(const std::string& name) {
  std::string text;
  if (!datafs::read(FOLDER + name + ".json", text)) throw std::runtime_error("no " + (FOLDER + name) + ".json");
  return Json::parse(text);
}

/** one set, read once */
struct Set {
  std::string name;
  std::once_flag once;
  std::unordered_map<std::string, Json> rows;
  void load() {
    std::call_once(once, [this] {
      for (auto& [key, row] : readJson(name).o) rows.emplace(key, std::move(row));
    });
  }
};

struct Index {
  std::vector<std::unique_ptr<Set>> sets;
  std::unordered_map<std::string, Set*> of;  // builder -> its set
  Index() {
    Json all;
    try {
      all = readJson("index");
    } catch (const std::exception& e) {
      std::fprintf(stderr, "[landmarks] %s: no tower rows\n", e.what());
    }
    for (auto& [name, keys] : all.o) {
      sets.push_back(std::make_unique<Set>());
      sets.back()->name = name;
      for (const Json& k : keys.a) of.emplace(k.s, sets.back().get());
    }
  }
};
inline Index& index() {
  static Index I;
  return I;
}

inline bool has(const std::string& key) { return index().of.count(key) != 0; }

inline paris_d3::CanopyOpts canopyOf(const Json& j) {
  paris_d3::CanopyOpts o;
  auto number = [&](const char* k, std::optional<double>& to) { if (const Json* v = j.find(k)) to = v->n; };
  auto text = [&](const char* k, std::optional<std::string>& to) { if (const Json* v = j.find(k)) to = v->s; };
  o.clear = j["clear"].n;
  number("thick", o.thick), number("every", o.every), number("postR", o.postR), number("lip", o.lip);
  text("slab", o.slab), text("fascia", o.fascia), text("post", o.post);
  return o;
}

/** False for a name that is no row. */
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  const auto it = index().of.find(key);
  if (it == index().of.end()) return false;
  it->second->load();
  const Json& row = it->second->rows.at(key);
  if (const Json* c = row.find("canopy")) return paris_d3::canopy(out, fit, canopyOf(*c)), true;
  tower(out, fit, tower_spec_json::read(row, fit));
  if (row.has("deckWays")) paris_d3::cutDeckWays(out, fit);
  if (row.has("domeImax")) paris_d3::cutDomeImax(out, fit);
  sf_tower_row_signs::extras(key, out, fit);  // the lettering of the three that have some
  return true;
}

}  // namespace tower_rows
}  // namespace geo
