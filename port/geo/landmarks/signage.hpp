// landmarks/signage.ts — sign(): `sign(out, spec, where)` pushes a PlacedSign onto `out.signs` and draws NOTHING into the mesh (the renderer realises it as
// its own distance-gated texture mesh: godot/src/signs_port.cpp via geo/landmark_signs.hpp). SignSpec and PlacedSign live in mesh_builder.hpp (MeshBuilder holds
// them); this file is the TS `place()` arithmetic and the two call shapes. A builder whose C++ port fills `signs` is listed in the golden's SG_PORTED.
#pragma once
#include <optional>
#include <string>
#include "models.hpp"
#include "../js_atrig.hpp"
#include "../jsnum.hpp"

namespace geo {

constexpr double SIGN_PI = 3.141592653589793;  // Math.PI, for the builders' `heading: Math.PI`

// signage.ts SignPlace: on edge `edge` of `ring`, `along` of the way across (0.5 centred), centre y; or (point = true) at x, y, z facing `heading` (0 faces +z)
struct SignPlace {
  std::vector<P2> ring; int edge = 0; double y = 0; std::optional<double> along;
  bool point = false; double x = 0, z = 0; std::optional<double> heading;
};

// signage.ts:158 place(): the arithmetic of sign(), without the MeshBuilder
inline PlacedSign place(const SignSpec& spec, const SignPlace& where) {
  PlacedSign o; o.spec = spec;
  if (!where.point) {
    const std::vector<P2>& r = where.ring;
    const P2 a = r[(size_t)(where.edge % (int)r.size())];
    const P2 b = r[(size_t)((where.edge + 1) % (int)r.size())];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double u = (where.along ? *where.along : 0.5) * L;
    // the same frame as edgeAt(): outward normal (tz, -tx), heading atan2(tz, -tx)
    o.x = a.x + tx * u; o.y = where.y; o.z = a.z + tz * u; o.heading = jsAtan2(tz, -tx);
    return o;
  }
  o.x = where.x; o.y = where.y; o.z = where.z; o.heading = where.heading ? *where.heading : 0;
  return o;
}

// signage.ts:150 sign(): records the sign on `out.signs`
inline void sign(MeshBuilder& out, const SignSpec& spec, const SignPlace& where) { out.signs.push_back(place(spec, where)); }

/** sign() at a point: SignPlace { x, y, z, heading } (heading omitted = 0, signage.ts place()) */
inline SignPlace signPoint(double x, double y, double z, std::optional<double> heading = std::nullopt) { SignPlace w; w.point = true; w.x = x; w.y = y; w.z = z; w.heading = heading; return w; }

/** String.prototype.length of a UTF-8 string (UTF-16 code units); landmark headers must not include signs.hpp (it drags buildings.hpp's names into every TU) */
inline size_t jsLen16(const std::string& s) {
  size_t n = 0;
  for (size_t i = 0; i < s.size(); i++) { const unsigned char c = (unsigned char)s[i]; if ((c & 0xC0) != 0x80) n += c >= 0xF0 ? 2 : 1; }
  return n;
}

// parts.ts:105 signText's options
struct SignTextOpts { bool lit = false; std::optional<double> tag; std::optional<bool> vertical; std::optional<double> heading; };

// parts.ts:113 signText(out, text, cx, cy, z, h, c, opts): text painted or applied on a wall, a flat grotesque bold sign (a real typeface now), centred at (cx, cy), facing +z (or `heading`)
inline void signText(MeshBuilder& out, const std::string& text, double cx, double cy, double z, double h, const Rgb& c, const SignTextOpts& opts = SignTextOpts()) {
  const bool lit = opts.lit || (opts.tag && *opts.tag == EMIT);
  SignSpec sp; sp.type = "flat"; sp.text = text; sp.h = h; sp.face = "grotesque"; sp.weight = "bold"; sp.colour = c; sp.lit = lit ? "self" : "none"; sp.vertical = opts.vertical;
  sign(out, sp, signPoint(cx, cy, z, opts.heading ? *opts.heading : 0.0));
}
inline void signText(MeshBuilder& out, const std::string& text, double cx, double cy, double z, double h, const Rgb& c, double heading) {
  SignTextOpts o; o.heading = heading; signText(out, text, cx, cy, z, h, c, o);
}

}  // namespace geo
