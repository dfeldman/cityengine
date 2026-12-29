// profile/furniture.hpp — what stands on the pavement: rows along the kerb (furniture) and hydrants; what each thing looks like: furniture_set.hpp.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Bollards {
  std::string colour;
  double spacing = 0, height = 0, maxPavement = 0;   // metres; no bollards on a pavement wider than the last
};

struct HydrantPaint {
  struct Top { std::string colour; double weight = 0; };
  std::string body;
  std::vector<Top> tops;
};

struct Furniture {
  bool lampPosts = true, boulevardLamps = false, wallLamps = false;
  bool benches = true, terraces = false;
  bool clutter = false;                    // the full pavement of an American downtown: bins, boxes, news racks, posters
  std::optional<Bollards> bollards;
  bool hydrants = false;
  std::optional<HydrantPaint> hydrantPaint;
};

inline void parse(Furniture& f, const Json& j) {
  const Json& o = j["furniture"];
  take(o, "lampPosts", f.lampPosts); take(o, "boulevardLamps", f.boulevardLamps); take(o, "wallLamps", f.wallLamps);
  take(o, "benches", f.benches); take(o, "terraces", f.terraces); take(o, "clutter", f.clutter);
  if (const Json& b = o["bollards"]; b.type == Json::Obj) {
    Bollards got;
    take(b, "colour", got.colour); take(b, "spacing", got.spacing); take(b, "height", got.height); take(b, "maxPavement", got.maxPavement);
    f.bollards = got;
  }
  take(j, "hydrants", f.hydrants);
  if (const Json& p = j["hydrantPaint"]; p.type == Json::Obj) {
    HydrantPaint got;
    take(p, "body", got.body);
    for (const Json& t : p["tops"].a) if (t.a.size() == 2) got.tops.push_back({t.a[0].s, t.a[1].n});
    f.hydrantPaint = got;
  }
}

}  // namespace profile
}  // namespace geo
