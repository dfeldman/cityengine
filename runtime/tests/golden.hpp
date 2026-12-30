// golden.hpp — the small goldens in git (runtime/tests/golden/*.jsonl): one record a line, inputs and what the C++ makes of them.
// Long lists of numbers stand there as a digest ("~count min max sum hash"), written and read by jsonDiff (compare.hpp).
// Remake after a wanted change:  REMAKE=1 ONLY='terraces_test' bash runtime/tools/check.sh  (all of them: without ONLY), run again without REMAKE, read the git diff.
// A remake writes what jsonDiff and numEq compare; what a test compares by hand (!=) it cannot write: the second run then still fails.
#pragma once
#include <deque>
#include <fstream>
#include <string>
#include "compare.hpp"

namespace geo::golden {

/** A golden read line by line; records stay in memory, so that a remake can write them back. */
class Lines {
 public:
  explicit Lines(std::string file) : path(std::move(file)), in(path) { ok = (bool)in; }
  Lines(const Lines&) = delete;
  ~Lines() {
    if (!remaking() || !ok || records.empty()) return;
    std::string line;
    while (next(line)) rec(line);   // a test that stopped early: the rest stays as it was
    std::ofstream out(path);
    for (const Json& r : records) out << text(r) << '\n';
  }
  explicit operator bool() const { return ok; }
  bool next(std::string& line) {
    while (std::getline(in, line)) if (!line.empty()) return true;
    return false;
  }
  /** the line as a record; the reference stays good */
  const Json& rec(const std::string& line) { return records.emplace_back(Json::parse(line)); }
  /** a new case, in a remake only */
  void add(const Json& j) { records.push_back(j); }

 private:
  /** a record as text, every number as short as it reads back exactly */
  static std::string text(const Json& j) {
    if (j.type == Json::Num && std::isfinite(j.n)) {
      char b[40];
      for (int digits : {15, 16, 17}) { std::snprintf(b, sizeof b, "%.*g", digits, j.n); if (std::strtod(b, nullptr) == j.n) break; }
      return b;
    }
    if (j.type != Json::Arr && j.type != Json::Obj) return j.dump();
    std::string s(1, j.type == Json::Arr ? '[' : '{');
    for (size_t i = 0; i < j.a.size(); i++) s += (i ? "," : "") + text(j.a[i]);
    for (size_t i = 0; i < j.o.size(); i++) s += (i ? "," : "") + Json(j.o[i].first).dump() + ":" + text(j.o[i].second);
    return s + (j.type == Json::Arr ? ']' : '}');
  }

  std::string path;
  std::ifstream in;
  bool ok = false;
  std::deque<Json> records;
};

/** a mesh as its counts and hashes, under its name (H: MeshHash, mesh_hash.hpp) */
template <class H> Json meshCase(const std::string& name, const H& h) {
  const auto hex = [](uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return Json(std::string(b)); };
  Json j = Json::object();
  j.set("case", name); j.set("nv", (double)h.nv); j.set("ni", (double)h.ni);
  j.set("hP", hex(h.hP)); j.set("hN", hex(h.hN)); j.set("hU", hex(h.hU)); j.set("hC", hex(h.hC)); j.set("hI", hex(h.hI));
  return j;
}

/** what is wrong with a mesh whatever it shows: "" when it can be drawn and lit (M: MeshBuilder) */
template <class M> std::string unsoundMesh(const M& m) {
  const size_t nv = m.positions.size() / 3;
  if (m.normals.size() != nv * 3 || m.uvs.size() != nv * 2 || m.colors.size() != nv * 4 || m.indices.size() % 3) return "stream lengths";
  for (const auto* s : {&m.positions, &m.normals, &m.uvs, &m.colors}) for (double v : *s) if (!std::isfinite(v)) return "not a number";
  for (uint32_t i : m.indices) if (i >= nv) return "index past the end";
  return "";
}

}  // namespace geo::golden
