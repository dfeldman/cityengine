// tower_spec_json.hpp — reads a TowerSpec (tower.hpp) from JSON: the rows of runtime/data/landmarks/*.json.
// The names are those of the structs. A colour is "#rrggbb" or [r, g, b] (0 to 1). A length is a number, or the building's own
// height: "height", "0.82 * height". `"glass": "wall"` = the same paint as the wall (TowerFace::glassIsWall).
#pragma once
#include <cstdlib>
#include <stdexcept>
#include "../../base/json.hpp"
#include "tower.hpp"

namespace geo {
namespace tower_spec_json {

struct Reader {
  const Fit& fit;

  double length(const Json& v) const {
    if (v.type == Json::Num) return v.n;
    if (v.s == "height") return fit.height;
    char* end = nullptr;
    const double times = std::strtod(v.s.c_str(), &end);
    if (std::string(end) != " * height") throw std::runtime_error("tower row: not a length: " + v.s);
    return times * fit.height;
  }

  static Rgb colour(const Json& v) {
    if (v.type == Json::Arr) return Rgb{v.a.at(0).n, v.a.at(1).n, v.a.at(2).n};
    const long c = std::strtol(v.s.c_str() + 1, nullptr, 16);
    return Rgb{((c >> 16) & 255) / 255.0, ((c >> 8) & 255) / 255.0, (c & 255) / 255.0};
  }

  void take(const Json& j, const char* key, double& to) const {
    if (const Json* v = j.find(key)) to = length(*v);
  }
  void take(const Json& j, const char* key, std::optional<double>& to) const {
    if (const Json* v = j.find(key)) to = length(*v);
  }
  void take(const Json& j, const char* key, Rgb& to) const {
    if (const Json* v = j.find(key)) to = colour(*v);
  }
  void take(const Json& j, const char* key, std::optional<Rgb>& to) const {
    if (const Json* v = j.find(key)) to = colour(*v);
  }
  void take(const Json& j, const char* key, std::string& to) const {
    if (const Json* v = j.find(key)) to = v->s;
  }
  void take(const Json& j, const char* key, bool& to) const {
    if (const Json* v = j.find(key)) to = v->b;
  }

  static FaceKind kind(const std::string& s) {
    static const char* const NAMES[] = {"punched", "bands", "fins", "curtain", "xbrace", "blank", "bays"};  // in the order of FaceKind
    for (int i = 0; i < 7; i++)
      if (s == NAMES[i]) return (FaceKind)i;
    throw std::runtime_error("tower row: no such face: " + s);
  }

  TowerFace face(const Json& j) const {
    TowerFace f;
    f.kind = kind(j["kind"].s);
    take(j, "wall", f.wall);
    if (const Json* g = j.find("glass")) {
      f.glassIsWall = g->type == Json::Str && g->s == "wall";
      f.glass = f.glassIsWall ? f.wall : colour(*g);
    }
    take(j, "floor", f.floor), take(j, "pitch", f.pitch), take(j, "solid", f.solid), take(j, "depth", f.depth);
    take(j, "continuous", f.continuous), take(j, "brace", f.brace), take(j, "arched", f.arched);
    take(j, "head", f.head), take(j, "material", f.material);
    if (const Json* b = j.find("bay")) {
      f.bay = TowerFace::Bay{};   // (emplace() does not compile with clang on libstdc++)
      take(*b, "depth", f.bay->depth), take(*b, "round", f.bay->round);
    }
    return f;
  }

  Crown crown(const Json& j) const {
    Crown c;
    take(j, "kind", c.kind), take(j, "height", c.height), take(j, "colour", c.colour), take(j, "material", c.material);
    if (const Json* p = j.find("pier")) c.pier = p->b;
    take(j, "inset", c.inset), take(j, "dormers", c.dormers), take(j, "radius", c.radius), take(j, "drum", c.drum);
    take(j, "steps", c.steps), take(j, "width", c.width), take(j, "pitch", c.pitch), take(j, "n", c.n);
    if (const Json* f = j.find("face")) c.face = face(*f);
    if (const Json* p = j.find("cap")) c.cap = std::make_shared<Crown>(crown(*p));
    return c;
  }

  Tier tier(const Json& j) const {
    Tier t;
    take(j, "to", t.to), take(j, "inset", t.inset);
    t.face = face(j["face"]);
    if (const Json* c = j.find("cornice")) {
      t.cornice.emplace();
      take(*c, "depth", t.cornice->depth), take(*c, "height", t.cornice->height), take(*c, "colour", t.cornice->colour);
    }
    return t;
  }

  BaseSpec base(const Json& j) const {
    BaseSpec b;
    take(j, "height", b.height);
    b.face = face(j["face"]);
    if (const Json* c = j.find("canopy")) {
      b.canopy.emplace();
      take(*c, "depth", b.canopy->depth), take(*c, "colour", b.canopy->colour);
    }
    return b;
  }

  TowerSpec spec(const Json& j) const {
    TowerSpec s;
    take(j, "height", s.height), take(j, "roof", s.roof), take(j, "penthouse", s.penthouse);
    if (const Json* b = j.find("base")) s.base = base(*b);
    if (const Json* l = j.find("tiers"))
      for (const Json& t : l->a) s.tiers.push_back(tier(t));
    if (const Json* l = j.find("cornices"))
      for (const Json& c : l->a) {
        CornicePlace p;
        take(c, "at", p.at), take(c, "depth", p.depth), take(c, "height", p.height), take(c, "colour", p.colour);
        s.cornices.push_back(p);
      }
    if (const Json* c = j.find("crown")) s.crown = crown(*c);
    return s;
  }
};

/** the tower a row describes, for this building */
inline TowerSpec read(const Json& row, const Fit& fit) { return Reader{fit}.spec(row); }

}  // namespace tower_spec_json
}  // namespace geo
