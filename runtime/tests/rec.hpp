// Replays recorder logs (runtime/golden/recorder/rec-runtime.ts) in C++ tests: read the records of one "mod:fn", decode the
// snapshot encoding, compare results and MeshBuilder deltas.
//   snapshot encoding: {__u:1} undefined · {__n:"NaN"|"Infinity"|"-Infinity"} · {__fn:name} · {__mb:vertexCount}
//   {__typed:"Float32Array", a:[…]} · {__map:[[k,v]…]} · {__set:[…]} · {__obj:"ClassName"} · {__cycle:1} · {__deep:1}
#pragma once
#include <cmath>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#include "compare.hpp"
#include "mesh_builder.hpp"
#include "old_words.hpp"

namespace geo {

inline bool recUndef(const Json& j) { return j.type == Json::Obj && j.has("__u"); }
inline bool recNullish(const Json& j) { return j.isNull() || recUndef(j); }
inline double recNum(const Json& j) {
  if (j.type == Json::Num) return j.n;
  if (j.type == Json::Obj && j.has("__n")) {
    const std::string& s = j["__n"].s;
    return s == "Infinity" ? INFINITY : s == "-Infinity" ? -INFINITY : NAN;
  }
  return NAN;
}
// a snapshot array (or typed array) as doubles
inline std::vector<double> recNums(const Json& j) {
  std::vector<double> v;
  const Json& a = (j.type == Json::Obj && j.has("__typed")) ? j["a"] : j;
  for (const Json& x : a.a) v.push_back(recNum(x));
  return v;
}
// {x,z}[] snapshot → Ring
inline Ring recRing(const Json& j) {
  Ring r;
  for (const Json& p : j.a) r.push_back({recNum(p["x"]), recNum(p["z"])});
  return r;
}
// a C++ number as the recorder would have written it
inline Json recEnc(double v) {
  if (std::isfinite(v)) return Json(v);
  Json o = Json::object();
  o.set("__n", std::isnan(v) ? "NaN" : v > 0 ? "Infinity" : "-Infinity");
  return o;
}
inline Json recUndefined() { Json o = Json::object(); o.set("__u", 1); return o; }

// The records of `key` ("render/buildings.ts:capPolygon") from a log, in call order.
inline std::vector<Json> recLoad(const std::string& path, const std::string& key) {
  std::vector<Json> out;
  std::ifstream f(path);
  std::string line, needle = "\"k\":\"" + key + "\"";
  while (std::getline(f, line)) {
    if (line.find(needle) == std::string::npos) continue;
    out.push_back(Json::parse(oldWords(line)));
  }
  return out;
}

// compare what the call appended to MeshBuilder argument `arg` with a C++ builder that started EMPTY (indices rebased by v0)
inline std::string recMbDiff(const Json& rec, int arg, const MeshBuilder& got, double eps = 1e-9) {
  for (const Json& m : rec["mb"].a) {
    if ((int)m["arg"].n != arg) continue;
    const double v0 = m["v0"].n;
    auto cmp = [&](const char* tag, const std::vector<double>& want, const std::vector<double>& have) -> std::string {
      if (want.size() != have.size()) return std::string(tag) + " length want " + std::to_string(want.size()) + " got " + std::to_string(have.size());
      for (size_t i = 0; i < want.size(); i++) {
        if (std::isnan(want[i]) && std::isnan(have[i])) continue;
        if (!numEq(want[i], have[i], eps)) return std::string(tag) + "[" + std::to_string(i) + "] want " + jsNumberToString(want[i]) + " got " + jsNumberToString(have[i]);
      }
      return "";
    };
    std::string d;
    if (!(d = cmp("P", recNums(m["P"]), got.positions)).empty()) return d;
    if (!(d = cmp("N", recNums(m["N"]), got.normals)).empty()) return d;
    if (!(d = cmp("U", recNums(m["U"]), got.uvs)).empty()) return d;
    if (!(d = cmp("C", recNums(m["C"]), got.colors)).empty()) return d;
    std::vector<double> wi = recNums(m["I"]), gi(got.indices.begin(), got.indices.end());
    for (double& x : wi) x -= v0;
    if (!(d = cmp("I", wi, gi)).empty()) return d;
    return "";
  }
  return "no mb record for arg " + std::to_string(arg);
}

}  // namespace geo
