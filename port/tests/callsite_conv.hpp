// callsite_conv.hpp — snapshot (rec.hpp encoding) → geo:: values and back, shared by rec_callsite_test and callsite_extra_test.
#pragma once
#include "deck_cap.hpp"
#include "footing.hpp"
#include "frontage.hpp"
#include "hand_looks.hpp"
#include "limestone_grade.hpp"
#include "passages.hpp"
#include "plan_json.hpp"
#include "recstream.hpp"
#include "sliver.hpp"

namespace geo {

// ret → JSON as the snapshot writes it: undefined → {__u}, number → recEnc
inline Json optJ(const std::optional<double>& v) { return v ? recEnc(*v) : Json(); }  // number | null

// {__map:[[k,v]…]} → [(k, v)]
inline const std::vector<Json>& mapEntries(const Json& m) { return m["__map"].a; }

inline StreetIndex indexOf(const Json& m) {
  StreetIndex g;
  for (const Json& kv : mapEntries(m)) for (const Json& s : kv[(size_t)1].a)
    g.push(kv[(size_t)0].s, {recNum(s["ax"]), recNum(s["az"]), recNum(s["bx"]), recNum(s["bz"]), recNum(s["reach"]), recNum(s["half"])});
  return g;
}
inline Json indexJson(const StreetIndex& g) {
  Json m = Json::object();
  Json es = Json::array();
  for (auto& kv : g.entries) {
    Json segs = Json::array();
    for (const StreetSeg& s : kv.second) {
      Json o = Json::object();
      o.set("ax", recEnc(s.ax)); o.set("az", recEnc(s.az)); o.set("bx", recEnc(s.bx)); o.set("bz", recEnc(s.bz)); o.set("reach", recEnc(s.reach)); o.set("half", recEnc(s.half));
      segs.push(o);
    }
    Json pair = Json::array(); pair.push(Json(kv.first)); pair.push(segs);
    es.push(pair);
  }
  m.set("__map", es);
  return m;
}
inline std::optional<double> numOrNone(const Json& j) { return j.type == Json::Num ? std::optional<double>(j.n) : std::nullopt; }
inline PackedEdge edgeOf(const Json& j) {
  PackedEdge e;
  e.id = j["id"].num(); e.points = recNums(j["points"]); e.width = j["width"].num(); e.walk = j["walk"].num();
  e.foot = optBool(j, "foot").value_or(false); e.bridge = optBool(j, "bridge").value_or(false); e.tunnel = optBool(j, "tunnel").value_or(false);
  e.passage = optBool(j, "passage").value_or(false); e.kind = optStr(j, "kind").value_or("");
  e.name = optStr(j, "name");
  if (j["heights"].type == Json::Arr) e.heights = recNums(j["heights"]);
  return e;
}
inline PackedBuilding buildingOf(const Json& j) {
  PackedBuilding b;
  b.id = j["id"].num(); b.ring = recNums(j["ring"]); b.style = optStr(j, "style").value_or(""); b.roof = optStr(j, "roof").value_or("");
  b.roofHeight = j["roofHeight"].num();
  b.levels = numOrNone(j["levels"]); b.height = numOrNone(j["height"]); b.minHeight = numOrNone(j["minHeight"]);
  b.levelsInferred = optBool(j, "levelsInferred").value_or(false);
  if (j["holes"].type == Json::Arr) for (const Json& h : j["holes"].a) b.holes.push_back(recNums(h));
  return b;
}
inline Ring ringOf(const Json& j) { return recRing(j); }
inline Json lookJson(const std::optional<AppearanceLook>& l) {
  if (!l) return Json();
  Json o = Json::object();
  if (l->style) o.set("style", Json(*l->style));
  if (l->levels) o.set("levels", Json(*l->levels));
  if (l->roof) o.set("roof", Json(*l->roof));
  if (l->sign) o.set("sign", Json(*l->sign));
  if (l->dormers) o.set("dormers", Json(*l->dormers));
  if (l->palette) o.set("palette", *l->palette);
  if (l->dress) o.set("dress", *l->dress);
  return o;
}
inline std::optional<AppearanceLook> lookOf(const Json& j) {
  if (j.type != Json::Obj || recUndef(j)) return std::nullopt;
  AppearanceLook k;
  k.style = optStr(j, "style"); k.levels = optNum(j, "levels"); k.roof = optStr(j, "roof"); k.sign = optStr(j, "sign"); k.dormers = optBool(j, "dormers");
  if (j["palette"].type == Json::Obj && !recUndef(j["palette"])) k.palette = recStrip(j["palette"]);
  if (j["dress"].type == Json::Obj && !recUndef(j["dress"])) k.dress = recStrip(j["dress"]);
  return k;
}
inline Json palettesJson(const std::vector<Palette>& v) { Json a = Json::array(); for (const Palette& p : v) a.push(toJson(p)); return a; }


}  // namespace geo
