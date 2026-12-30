// plan_json.hpp — a FacadePlan from a recorder snapshot (runtime/tests/rec.hpp). facade.ts has no such thing: the TS passes the
// object itself. The recorder drops the one function member (hasBalconyAt → {__fn}); the caller gives it (planBalconyFn).
#pragma once
#include "facade.hpp"

namespace geo {

// facade.ts:207 FacadePlan, read back from its snapshot (palette/dress/storeys/window… as the recorder wrote them)
inline FacadePlan planFromJson(const Json& j, std::function<bool(int)> hasBalconyAt) {
  FacadePlan p;
  p.style = j["style"].s;
  p.palette = paletteFromJson(j["palette"]);
  p.height = j["height"].num(); p.levels = j["levels"].num();
  for (const Json& s : j["storeys"].a) {
    Storey st; st.y0 = s["y0"].num(); st.y1 = s["y1"].num(); st.kind = s["kind"].s; st.index = s["index"].num();
    p.storeys.push_back(st);
  }
  p.bayWidth = j["bayWidth"].num();
  p.window.kind = j["window"]["kind"].s; p.window.widthFrac = j["window"]["widthFrac"].num();
  p.window.heightFrac = j["window"]["heightFrac"].num(); p.window.sill = j["window"]["sill"].num();
  p.ground = j["ground"].s;
  p.institution = optBool(j, "institution");
  p.top = j["top"].s;
  p.hasBalconyAt = std::move(hasBalconyAt);
  p.glassTint = optStr(j, "glassTint");
  if (const Json* d = j.find("dress")) if (d->type == Json::Obj) { Dress dr; applyDressPatch(dr, *d); p.dress = dr; }
  p.noFireEscape = optBool(j, "noFireEscape");
  return p;
}

// a snapshot with its undefined members ({__u}) and function members ({__fn}) removed, to diff against toJson(plan)
inline Json recStrip(const Json& j) {
  if (j.type == Json::Arr) { Json o = Json::array(); for (const Json& x : j.a) o.push(recStrip(x)); return o; }
  if (j.type != Json::Obj) return j;
  Json o = Json::object();
  for (auto& kv : j.o) {
    const Json& v = kv.second;
    if (v.type == Json::Obj && (v.has("__u") || v.has("__fn"))) continue;
    o.set(kv.first, recStrip(v));
  }
  return o;
}

}  // namespace geo
