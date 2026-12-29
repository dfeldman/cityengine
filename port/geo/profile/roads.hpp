// profile/roads.hpp — the look of streets: paint, crossings, signals, brick, and the rails over them.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

/** pavements of brick: the named streets, and a share of all others */
struct BrickStreets {
  std::vector<std::string> names;
  double share = 0;
  std::array<double, 3> colour{0, 0, 0};
};

struct Roads {
  std::string paint;                       // "" = the United States' marks, "fr"
  std::string crossings = "zebra";         // zebra, bands, continental
  std::string centreLine = "white";        // white, doubleYellow
  std::string signals = "post";            // post, mastArm, fr
  std::string viaduct;                     // the style of elevated rails: "iron" (columns of stone and iron); "" = plain
  std::string elevatedRailColour = "#3a3d40";
  std::optional<BrickStreets> brick;
  std::set<std::string> elevatedWalks;     // names of the gardens and walks on old viaducts
};

inline void take(const Json& j, const char* k, std::optional<BrickStreets>& out) {
  const Json* v = j.find(k);
  if (!v || v->type != Json::Obj) return;
  BrickStreets b;
  take(*v, "names", b.names); take(*v, "share", b.share); take(*v, "colour", b.colour);
  out = std::move(b);
}

inline void parse(Roads& r, const Json& j) {
  take(j, "roadPaint", r.paint);
  take(j, "crossings", r.crossings);
  take(j, "centreLine", r.centreLine);
  take(j, "signals", r.signals);
  take(j, "viaduct", r.viaduct);
  take(j, "elevatedRailColour", r.elevatedRailColour);
  take(j, "brickStreets", r.brick);
  if (const Json* walks = j.find("elevatedWalks")) for (const Json& w : walks->a) if (w["name"].type == Json::Str) r.elevatedWalks.insert(w["name"].s);
}

}  // namespace profile
}  // namespace geo
