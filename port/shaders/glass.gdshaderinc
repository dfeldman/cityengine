// glass.gdshaderinc — the glass wall of a modern building: panes that each mirror the sky a little differently, mullions that stand out, spandrels, blinds, lit rooms, plant floors and a lobby.
// One face, all worked out per pixel: no triangles, no pictures. Thin things are the share of the pixel they cover (gw_box), so near and far agree and nothing shimmers.
// Used by landmark-surface.gdshaderinc (custom towers) and facade-material.gdshaderinc (generic ones). b_tr[23].y: how much of it (quality.h rayGlass): 2 all, 1 no rooms and no depth, 0 also no city in it
const float GL_CALM = 0.65;        // how much of the mirrored town is evened out 110 m away (none within 30 m)
const float GL_TILT = 0.0060;      // how far a pane leans out of its wall, radians
const float GL_BOW = 0.0075;       // how much more its edge leans than its middle: a mirrored cloud bends in every pane
const float GL_TONE = 0.16;        // panes are from several batches: their brightness, +-
const float GL_MULL = 0.055;       // a mullion's width and how far it stands out, m
const float GL_MULL_D = 0.16;
const float GL_RAIL = 0.07;        // the rail at a floor, the same
const float GL_RAIL_D = 0.09;
const float GL_SPAN = 0.26;        // the share of a storey that is spandrel
const float GL_DULL = 0.62;        // what a spandrel mirrors, of what glass does
const float GL_BLIND = 0.24;       // the share of panes with a blind down, by day
const float GL_SHUTTERS = 0.46;   // the share of wooden shutters where a builder asks for them (the national library)
const float GL_DAYLIT = 0.22;      // rooms with their lamps on by day; their light
const float GL_DAYLAMP = 0.085;
const float GL_LATE = 0.42;        // after dark: the share of rooms still lit on a middling floor; their light
const float GL_LAMP = 0.32;
const float GL_TINTED = 0.42;      // how much the glass's own colour tints what it mirrors
const float GL_PLANT = 17.0;       // one storey in so many is louvres (a sheet of a whole tower only)
const float GL_PLANT_UP = 25.0;    // none lower than this, m
const float GL_HALL = 5.4;         // the street level: its height, a pane's width there, m; its light by day and night
const float GL_HALL_W = 2.7;
const float GL_HALL_DAY = 0.10;
const float GL_HALL_NIGHT = 0.11;
const float GL_FAR_MIRROR = 900.0; // beyond this a pane mirrors the sky alone, m
#define gw_level b_tr[23].y

// the share of a pixel f wide that lies on strips [k + a, k + a + w] (k whole); all in periods
float gw_box(float u, float a, float w, float f) { if (w >= 1.0) return 1.0; f = max(f, 1e-4); float x = u - a, p = x + 0.5 * f, q = x - 0.5 * f; return clamp((floor(p) * w + min(fract(p), w) - floor(q) * w - min(fract(q), w)) / f, 0.0, 1.0); }

struct GlWall {
  vec3 n, T, B;      // its side; along it; up it
  vec2 p, f;         // the place on it, metres from the corner of a pane; metres a pixel
  vec2 cell;         // a pane's width, a storey's height, m
  float key;         // which quad this is, where each pane is one (a whole number)
  float house;       // which building, 0 .. 1
  vec3 glass;        // the glass's colour, linear
  vec3 metal;        // the frames'
  float coat;        // what it throws back square on
  float up;          // metres above the street
  float span;        // the share of spandrel (0: none)
  float mull;        // the mullions' width and depth, times the usual (0: there are real ones)
  bool sheet;        // a whole tower's wall in one piece: plant floors and a street level are up to us
  float blinds;      // the share of panes with a blind; above 0.35 they are shutters, the whole pane high
  vec3 blind;        // its colour
  bool hall;         // tall clear glass with a lobby behind
};
vec3 gw_sky(vec3 d, float lod) { return d.y > 0.015 ? tr_skyAt(d, lod) : tr_skyLow * 0.5; }
vec3 gw_mirror(vec3 p, vec3 d, float lod, float wide) {
  if (gw_level < 0.5 || tr_mirrors < 0.5 || !tr_on || length(p - tr_eye) > min(tr_reach, GL_FAR_MIRROR)) return gw_sky(d, lod);
  TrHit h = tr_march(p, d, 320.0); if (h.kind == 0 || h.kind == 4) return mix(vec3(0.03, 0.045, 0.02) * (tr_sun * 0.5 + tr_skyUp), gw_sky(d, lod), h.thru);
  vec3 seen = mix(tr_hitLight(p, d, h, true, wide), tr_fogOf(d), 1.0 - exp(-h.t * tr_fogD));
  return mix(seen, (tr_skyLow * 0.5 + tr_ambient(p, d)) * 0.35, GL_CALM * smoothstep(30.0, 110.0, length(p - tr_eye)));   // (from afar what a pane mirrors is one tone more than a picture: thin bright columns ran along the walls with every step)
}
// a room behind a pane, met by the eye's ray: rel from the pane's middle, m. x: how bright a wall, a floor or a ceiling is there; y: 1 on a lamp in the ceiling
vec2 gw_room(vec3 v, vec3 n, vec3 T, vec3 B, vec2 rel, vec2 half_, float deep, float k) {
  float dn = max(dot(v, n), 0.05); vec2 d = -vec2(dot(v, T), dot(v, B)); d += step(abs(d), vec2(1e-4)) * 1e-4; vec2 e = (sign(d) * half_ - rel) / d; float t = min(deep / dn, min(e.x, e.y)), z = t * dn / deep; vec2 q = rel + d * t;
  if (t == e.y) { if (d.y < 0.0) return vec2(0.30 + 0.25 * (1.0 - z), 0.0); vec2 g = vec2(q.x / 1.5, z * deep / 1.8); g = abs(fract(g + k) - 0.5); return vec2(0.75 - 0.25 * z, step(g.x, 0.36) * step(g.y, 0.09)); }
  float low = smoothstep(-half_.y, half_.y * 0.6, q.y); if (t == e.x) return vec2((0.45 + 0.4 * low) * (1.0 - 0.25 * z), 0.0);
  if (deep > 8.0) { float j = abs(fract(q.x / 1.35 + k) - 0.5), r = q.y + half_.y, door = step(fract(k * 5.3), 0.6) * step(abs(q.x), 1.5) * step(r, 2.6), desk = step(abs(q.x - 1.8 * (k - 0.5)), 1.9) * step(r, 1.1) * (1.0 - door); return vec2((0.35 + 0.55 * low) * (1.0 - 0.35 * step(0.485, j)) * (1.0 - 0.6 * door) * (1.0 - 0.7 * desk), 0.0); }   // a lobby: panelled wall, lift doors or a desk
  float b = floor(q.x * 1.3 + k * 17.0); return vec2((0.45 + 0.35 * low) * (1.0 - 0.45 * step(q.y + half_.y, 0.8 + 1.1 * tr_hash(vec2(b, k * 9.0)))), 0.0);
}
vec3 gw_wall(GlWall w, vec3 P, vec3 v, float night_) {
  float nv = max(dot(v, w.n), 0.03); vec2 s = clamp(vec2(dot(v, w.T), dot(v, w.B)) / nv, -12.0, 12.0); bool full = gw_level > 1.5;
  bool foot = w.sheet && w.up < GL_HALL, hall = w.hall || foot; vec2 cell = foot ? vec2(GL_HALL_W, GL_HALL) : w.cell; vec2 pos = foot ? vec2(w.p.x, w.up) : w.p, u = pos / cell, f = w.f / cell, id = floor(u), q = fract(u);
  float big = max(f.x, f.y), k = 1.0 - smoothstep(0.30, 1.0, big);   // 1: every pane can be told from the next .. 0: only their average
  float level = floor((P.y - (hall ? 0.0 : q.y * cell.y)) / cell.y + 0.137);   // which storey, over all the faces of a building
  bool plant = w.sheet && !hall && w.up > GL_PLANT_UP && mod(level + floor(w.house * GL_PLANT), GL_PLANT) < 0.5;
  float face = floor(atan(w.n.x, w.n.z) * 4.0) + floor(w.house * 97.0) * 5.0; vec2 me = vec2(id.x + w.key * 3.0, level) + face * vec2(1.7, 11.3); float h0 = tr_hash(me), h1 = tr_hash(me + 31.7), h2 = tr_hash(me + 77.1), h4 = tr_hash(vec2(level, floor(w.house * 97.0)) + 3.3), h3 = tr_hash(vec2(floor(id.x / 3.0 + h4 * 3.0) + w.key * 3.0, level) + face * vec2(2.3, 7.1));   // h3: one room, a few panes wide; h4: one storey
  // what stands before the glass: mullions and rails, each with a front and the side the eye sees of it
  float mw = GL_MULL * w.mull * (hall ? 1.8 : 1.0), md = full ? GL_MULL_D * w.mull : 0.0, rw = GL_RAIL * max(w.mull, 0.6), rd = full ? GL_RAIL_D * w.mull : 0.0, sx = -md * s.x, sy = -rd * s.y;
  float vf = gw_box(u.x, (sx - 0.5 * mw) / cell.x, mw / cell.x, f.x), va = gw_box(u.x, (min(sx, 0.0) - 0.5 * mw) / cell.x, (mw + abs(sx)) / cell.x, f.x), hf = gw_box(u.y, (sy - 0.5 * rw) / cell.y, rw / cell.y, f.y), ha = gw_box(u.y, (min(sy, 0.0) - 0.5 * rw) / cell.y, (rw + abs(sy)) / cell.y, f.y);
  float front = vf + hf - vf * hf, all_ = max(va + ha - va * ha, front), span = w.span > 0.0 && !hall ? gw_box(u.y, 0.0, w.span, f.y) : 0.0;
  // the mirror
  vec2 lean = ((vec2(h0, h1) - 0.5) * 2.0 * GL_TILT + (q - 0.5) * 2.0 * GL_BOW * (0.35 + h2)) * k; float swing = 2.0 * (GL_TILT + GL_BOW), lod = (1.0 - k) * log2(1.0 + swing * 325.0);   // (panes too small to see: the sky they scatter, blurred that much)
  vec3 np = normalize(w.n + w.T * lean.x + w.B * lean.y), r = reflect(-v, np); if (dot(r, w.n) < 0.02) r = normalize(r + w.n * (0.03 - dot(r, w.n)));
  float f0 = hall ? 0.10 : w.coat, F = f0 + (1.0 - f0) * pow(1.0 - nv, 5.0), gm = max(max(w.glass.r, w.glass.g), max(w.glass.b, 0.02)); vec3 tint = mix(vec3(1.0), w.glass / gm, hall ? 0.1 : GL_TINTED) * (1.0 + GL_TONE * (h2 - 0.5) * 2.0 * k);
  vec3 mir = gw_mirror(P + w.n * 0.15, r, lod, max(w.f.x, w.f.y) * 0.002 + swing * (1.0 - k)) * tint, amb = tr_ambient(P, w.n); float sunN = max(dot(w.n, tr_sunDir), 0.0);
  // what is behind it
  vec3 through = (w.glass / gm * 0.55 + 0.25) * clamp(0.2 + 5.0 * gm, 0.3, 1.0), in_ = w.glass * amb * 0.16 + 0.018 * amb; vec2 mid = (q - 0.5) * cell;
  if (hall) {
    float lit = mix(GL_HALL_DAY, GL_HALL_NIGHT, night_) * tr_unexpose; vec2 rm = vec2(0.6, 0.12); if (full && k > 0.0) { float bay = floor(u.x / 4.0); rm = mix(rm, gw_room(v, w.n, w.T, w.B, vec2(pos.x - (bay * 4.0 + 2.0) * cell.x, mid.y), vec2(2.0 * cell.x, 0.5 * cell.y), 9.0, tr_hash(vec2(bay, w.key + face))), k); }
    in_ = mix(vec3(1.0, 0.86, 0.68), vec3(0.85, 0.50, 0.26), step(0.62, tr_hash(vec2(floor(u.x / 4.0), face + 9.0))) * k) * lit * (rm.x + 5.0 * rm.y) + rm.x * 0.12 * amb; through = vec3(0.9);
  } else {
    float down = h1 < 0.5 ? h3 : h0, whole = step(0.35, w.blinds), bl = step(h2, w.blinds) * max(whole, smoothstep(-0.02, 0.02, q.y - (0.95 - 0.75 * floor(down * 5.0) / 4.0))); bl = mix(w.blinds * mix(0.55, 1.0, whole), bl, k);
    float late = mix(0.25, 1.7, h4 * h4) * GL_LATE, on_ = mix(late, step(fract(h3 * 7.31), late), k) * night_, day = mix(GL_DAYLIT, step(fract(h3 * 3.7), GL_DAYLIT), k) * (1.0 - night_); vec2 rm = vec2(0.55, 0.13);
    if (full && k > 0.0 && on_ + day > 0.01) rm = mix(rm, gw_room(v, w.n, w.T, w.B, mid, vec2(1.6 * cell.x, 0.5 * cell.y), 5.5, h3), k);
    vec3 lamp = mix(vec3(1.0, 0.78, 0.52), vec3(0.86, 0.94, 1.0), step(0.6, fract(h4 * 5.1 + 0.3 * step(0.8, h3)))) * tr_unexpose * (0.6 + 0.8 * fract(h3 * 13.0));
    in_ = in_ * (1.0 - bl) + bl * w.blind * (amb * 0.62 + tr_sun * sunN * 0.22) + lamp * (on_ * GL_LAMP + day * GL_DAYLAMP) * mix(rm.x + 5.0 * rm.y, 0.55, bl);
  }
  vec3 c = in_ * through * (1.0 - F) + mir * F; if (max(dot(r, tr_sunDir), 0.0) > 0.999) c += tr_sun * tr_sunSeen(P, w.n, false) * smoothstep(0.9993, 0.9999, dot(r, tr_sunDir)) * 40.0 * F * k;
  if (span > 0.002 || all_ > 0.002 || plant) {
    float sh = sunN > 0.0 && dot(tr_sun, vec3(1.0)) > 0.003 ? tr_sunSeen(P, w.n, true) : 0.0, across = max(dot(w.T * sign(s.x), tr_sunDir), 0.0); vec3 shone = amb + tr_sun * sunN * sh, gloss = mir / max(tint, vec3(0.2)) * (0.10 + 0.5 * pow(1.0 - nv, 4.0));
    vec3 sp = w.glass * 0.55 * shone * (1.0 - F * GL_DULL) + mir * F * GL_DULL; c = mix(c, sp, span);
    if (plant) { float slat = gw_box(pos.y / 0.24, 0.0, 0.42, w.f.y / 0.24); c = w.metal * shone * mix(0.62, 0.10, slat); }
    float sunA = nv > 0.0 ? across * sh * step(0.02, sunN) : 0.0; vec3 fr = w.metal * shone + gloss, side = w.metal * (amb * 0.62 + tr_sun * sunA); c = c * (1.0 - all_) + side * (all_ - front) + fr * front;   // (the front lies over its own side)
  }
  return c;
}
