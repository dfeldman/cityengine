// glass.gdshaderinc — the glass wall of a modern building: panes that each mirror the sky a little differently, mullions that stand out, spandrels, blinds, lit rooms, plant floors and a lobby.
// One face, all worked out per pixel: no triangles, no pictures. Thin things are the share of the pixel they cover (gw_box), so near and far agree and nothing shimmers.
// Used by landmark-surface.gdshaderinc (custom towers) and facade-material.gdshaderinc (generic ones). b_tr[23].y: how much of it (quality.h rayGlass): 2 all, 1 no rooms and no depth, 0 also no city in it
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
const float GL_DAYLAMP = 0.22;
const float GL_LATE = 0.30;        // after dark: the share of rooms still lit on a middling floor; their light
const float GL_LAMP = 0.85;
const float GL_WHOLE = 0.09;       // storeys lit from end to end: the cleaners, a trading floor; storeys gone home
const float GL_HOME = 0.30;
const float GL_TINTED = 0.42;      // how much the glass's own colour tints what it mirrors
const float GL_PLANT = 17.0;       // one storey in so many is louvres (a sheet of a whole tower only)
const float GL_PLANT_UP = 25.0;    // none lower than this, m
const float GL_HALL = 5.4;         // the street level: its height, a pane's width there, m; its light by day and night
const float GL_HALL_W = 2.7;
const float GL_HALL_DAY = 0.25;
const float GL_HALL_NIGHT = 0.24;
// a lobby told by its builder (tower.hpp glassCode, a tower's base): stone or metal piers at the builder's own bays, panes between them, a transom, a plinth that follows the pavement, here and there an entrance standing back
// panes a bay: 1, 2, 4 or 6. The steps (2.3, 4.6, 7.6 m) keep clear of the usual bays of 3 to 4 m: a bay's width is measured per pixel, and one on a step has a mullion that comes and goes
const float GL_LOB_PIER = 0.46;    // a pier's width and how far it stands out, m
const float GL_LOB_PIER_D = 0.22;
const float GL_LOB_TRANSOM = 2.95; // the bar over the door height, in storeys taller than 4.3 m
const float GL_LOB_PLINTH = 0.38;  // over the pavement, m
const float GL_LOB_LEAST = 1.9;   // m: on a hill each bay's glass begins over its own pavement; a bay with less left than this is plain wall
const float GL_LOB_RISE = 0.3;    // ... where the pavement stands so far over the sheet's foot
const float GL_LOB_DOORS = 6.0;    // one bay in so many is an entrance; its height, how far it stands back, a leaf's width, m
const float GL_LOB_DOOR_H = 2.75;
const float GL_LOB_DEEP = 1.1;
const float GL_LOB_LEAF = 0.95;
const float GL_LOB_LAMP = 0.5;     // the light in its ceiling after dark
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
  return mix(tr_hitLight(p, d, h, true, wide), tr_fogOf(d), 1.0 - exp(-h.t * tr_fogD));
}
// a room behind a pane, met by the eye's ray: rel from the pane's middle, m. x: how bright a wall, a floor or a ceiling is there; y: 1 on a lamp in the ceiling
vec2 gw_room(vec3 v, vec3 n, vec3 T, vec3 B, vec2 rel, vec2 half_, float deep, float k) {
  float dn = max(dot(v, n), 0.05); vec2 d = -vec2(dot(v, T), dot(v, B)); d += step(abs(d), vec2(1e-4)) * 1e-4; vec2 e = (sign(d) * half_ - rel) / d; float t = min(deep / dn, min(e.x, e.y)), z = t * dn / deep; vec2 q = rel + d * t;
  if (t == e.y) { if (d.y < 0.0) return vec2(0.30 + 0.25 * (1.0 - z), 0.0); vec2 g = vec2(q.x / 1.5, z * deep / 1.8); g = abs(fract(g + k) - 0.5); return vec2(0.75 - 0.25 * z, step(g.x, 0.36) * step(g.y, 0.09)); }
  float low = smoothstep(-half_.y, half_.y * 0.6, q.y); if (t == e.x) return vec2((0.45 + 0.4 * low) * (1.0 - 0.25 * z), 0.0);
  if (deep > 8.0) { float j = abs(fract(q.x / 1.35 + k) - 0.5), r = q.y + half_.y, door = step(fract(k * 5.3), 0.6) * step(abs(q.x), 1.5) * step(r, 2.6), desk = step(abs(q.x - 1.8 * (k - 0.5)), 1.9) * step(r, 1.1) * (1.0 - door); return vec2((0.35 + 0.55 * low) * (1.0 - 0.35 * step(0.485, j)) * (1.0 - 0.6 * door) * (1.0 - 0.7 * desk), 0.0); }   // a lobby: panelled wall, lift doors or a desk
  float b = floor(q.x * 1.3 + k * 17.0); return vec2((0.45 + 0.35 * low) * (1.0 - 0.45 * step(q.y + half_.y, 0.8 + 1.1 * tr_hash(vec2(b, k * 9.0)))), 0.0);
}
// a tower's lobby, austere: walls of large stone slabs, a polished floor, small round lamps; in each stretch lift doors or one large picture, a desk or a row of turnstiles.
// at: m from the stretch's middle and over the floor; hw, H: its half width and height; px: metres a pixel. rgb: how bright what is met; a: 1 on a lamp
const float GL_LOBBY_W = 13.0;     // a stretch, about, m
const float GL_LOBBY_D = 8.5;
const float GL_LOBBY_LIT = 2.2;    // how strong its lamps
const float GL_LOBBY_LOW = 5.5;    // storeys lower than this: two of them make one hall
vec3 gw_slab(vec2 p, vec2 size, vec3 stone, float key, float px) {
  vec2 g = p / size; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 i = floor(g), e = min(fract(g), 1.0 - fract(g)) * size; float vein = sin(p.x * 1.7 + 2.3 * sin(p.y * 1.3 + key * 20.0) + 6.0 * tr_hash(i + key * 9.0));
  return stone * (0.90 + 0.16 * tr_hash(i + key * 31.0) + 0.045 * vein) * (1.0 - 0.45 * (1.0 - smoothstep(0.006, 0.012 + px, min(e.x, e.y))) * min(1.0, 0.025 / max(px, 1e-3)));
}
vec4 gw_lobby(vec3 v, vec3 n, vec3 T, vec3 B, vec2 at, float hw, float H, float house, float key, float px) {
  vec3 d = vec3(-dot(v, T), -dot(v, B), max(dot(v, n), 0.05)); d.xy += (step(vec2(0.0), d.xy) * 2.0 - 1.0) * step(abs(d.xy), vec2(1e-4)) * 1e-4; px *= 1.6;
  float pick = floor(house * 3.999), side = fract(key * 7.3) < 0.5 ? -1.0 : 1.0; vec3 stone = pick < 0.5 ? vec3(0.62, 0.54, 0.43) : pick < 1.5 ? vec3(0.40, 0.40, 0.42) : pick < 2.5 ? vec3(0.68, 0.66, 0.62) : vec3(0.36, 0.30, 0.25), steel = vec3(0.30, 0.29, 0.28);
  vec2 e = vec2((sign(d.x) * hw - at.x) / d.x, ((d.y > 0.0 ? H : 0.0) - at.y) / d.y); float tz = GL_LOBBY_D / d.z, t = min(tz, min(e.x, e.y));
  // what stands free: a row of turnstiles, behind it the desk
  float t1 = 3.6 / d.z; if (t1 < t && fract(key * 3.7) < 0.62) { vec2 q = at + d.xy * t1; float x = q.x * side - 0.4; if (x > 0.0 && x < 5.0 && q.y < 1.02) { float u = fract(x / 0.98) * 0.98; if (u < 0.24) return vec4(steel * (q.y > 0.95 ? 2.2 : 0.9 + 0.5 * q.y), 0.0); if (q.y > 0.25 && q.y < 0.92 && abs(u - 0.61) > 0.03 && u > 0.30 && u < 0.92) stone *= vec3(0.80, 0.88, 0.86); } }
  float t2 = 5.6 / d.z; if (t2 < t) { vec2 q = at + d.xy * t2; float x = q.x * side + 2.6; if (abs(x) < 1.7 && q.y < 1.12) return vec4(q.y > 1.05 ? vec3(0.62, 0.60, 0.56) : gw_slab(q, vec2(1.7, 1.3), stone * 0.42, key, px) * (0.7 + 0.4 * q.y), 0.0); if (abs(x - 0.7) < 0.26 && q.y < 1.48) return vec4(vec3(0.05), 0.0); }   // (its screen)
  vec3 q = vec3(at, 0.0) + d * t; vec2 slab = vec2(1.9, 1.15);
  if (t == e.y) {
    if (d.y > 0.0) { vec2 g = vec2(q.x / 2.2, q.z / 2.1); g = (fract(g) - 0.5) * vec2(2.2, 2.1); float r = length(g); return vec4(vec3(0.44, 0.43, 0.41) * (1.0 + 0.5 * exp(-r * 3.0)) + 0.35 * smoothstep(GL_LOBBY_D - 0.9, GL_LOBBY_D, q.z), 1.0 - smoothstep(0.10, 0.13 + px, r)); }
    float back = q.z / GL_LOBBY_D; return vec4(gw_slab(q.xz, vec2(1.2, 1.2), stone * 0.42, key + 0.3, px) + stone * 0.22 * back * back, 0.0);   // (the wall mirrored in the floor)
  }
  float wash = 0.62 + 0.50 * smoothstep(0.0, H, q.y) - 0.10 * smoothstep(0.35, 0.0, q.y); if (t == e.x) return vec4(gw_slab(q.zy, slab, stone, key + 0.7, px) * wash * 0.85, 0.0);
  float x = q.x * side - 1.9; vec3 c = gw_slab(q.xy, slab, stone, key, px) * wash;
  if (fract(key * 5.1) < 0.5) {   // one picture: three fields of quiet colour
    vec2 p = vec2(x, q.y - 2.15) / vec2(1.75, 1.05); if (max(abs(p.x), abs(p.y)) < 1.0) { float h = fract(key * 11.9), cut = 0.5 * sin(p.x * 2.1 + key * 40.0) * 0.5 + (h - 0.5) * 0.7; vec3 a = 0.5 + 0.5 * cos(6.2832 * (vec3(0.0, 0.10, 0.22) + h)), b_ = 0.5 + 0.5 * cos(6.2832 * (vec3(0.05, 0.18, 0.30) + fract(h + 0.42)));
      c = (p.y > cut ? mix(vec3(0.66, 0.62, 0.55), a, 0.45) : p.y > cut - 0.35 ? vec3(0.12, 0.12, 0.13) : mix(vec3(0.40, 0.34, 0.28), b_, 0.5)) * 1.05; if (max(abs(p.x) * 1.75 - 1.70, abs(p.y) * 1.05 - 1.0) > 0.0) c = vec3(0.07); }
  } else if (abs(x) < 3.0 && q.y < 2.45) {   // lift doors
    float u = fract(x / 2.0) * 2.0 - 1.0; if (abs(u) < 0.62) c = abs(u) > 0.56 || q.y > 2.38 ? vec3(0.10) : mix(vec3(0.46, 0.37, 0.26), vec3(0.42, 0.43, 0.45), step(0.5, fract(house * 9.7))) * (0.75 + 0.35 * smoothstep(0.0, 2.4, q.y)) * (1.0 - 0.6 * (1.0 - smoothstep(0.008, 0.014 + px, abs(u)))); else if (abs(u - 0.8) < 0.05 && abs(q.y - 1.15) < 0.09) c = vec3(0.75, 0.70, 0.55);
  }
  return vec4(c, 0.0);
}
vec3 gw_wall(GlWall w, vec3 P, vec3 v, float night_) {
  float nv = max(dot(v, w.n), 0.03); vec2 s = clamp(vec2(dot(v, w.T), dot(v, w.B)) / nv, -12.0, 12.0); bool full = gw_level > 1.5;
  bool lob = w.hall && w.sheet; if (lob && w.up > 90.0) w.up = w.p.y;   // (the ground there is not known yet: the wall's own foot)
  bool foot = w.sheet && !lob && w.up < GL_HALL && w.up - w.p.y < 1.5, hall = w.hall || foot; vec2 cell = lob ? vec2(w.cell.x / (w.cell.x < 2.3 ? 1.0 : w.cell.x < 4.6 ? 2.0 : w.cell.x < 7.6 ? 4.0 : 6.0), w.cell.y) : foot ? vec2(GL_HALL_W, GL_HALL) : w.cell; vec2 pos = foot ? vec2(w.p.x, w.up) : w.p, u = pos / cell, f = w.f / cell, id = floor(u), q = fract(u);
  float big = max(f.x, f.y), k = 1.0 - smoothstep(0.30, 1.0, big);   // 1: every pane can be told from the next .. 0: only their average
  float level = floor((P.y - (hall ? 0.0 : q.y * cell.y)) / cell.y + 0.137);   // which storey, over all the faces of a building
  bool plant = w.sheet && !hall && w.up > GL_PLANT_UP && mod(level + floor(w.house * GL_PLANT), GL_PLANT) < 0.5;
  float face = floor(atan(w.n.x, w.n.z) * 4.0) + floor(w.house * 97.0) * 5.0; vec2 me = vec2(id.x + w.key * 3.0, level) + face * vec2(1.7, 11.3); float h0 = tr_hash(me), h1 = tr_hash(me + 31.7), h2 = tr_hash(me + 77.1), h4 = tr_hash(vec2(level, floor(w.house * 97.0)) + 3.3), h3 = tr_hash(vec2(floor(id.x / 3.0 + h4 * 3.0) + w.key * 3.0, level) + face * vec2(2.3, 7.1));   // h3: one room, a few panes wide; h4: one storey
  // what stands before the glass: mullions and rails, each with a front and the side the eye sees of it
  float mw = GL_MULL * w.mull * (lob ? 1.1 : hall ? 1.8 : 1.0), md = full ? GL_MULL_D * w.mull : 0.0, rw = GL_RAIL * max(w.mull, 0.6), rd = full ? GL_RAIL_D * w.mull : 0.0, sx = -md * s.x, sy = -rd * s.y;
  float vf = gw_box(u.x, (sx - 0.5 * mw) / cell.x, mw / cell.x, f.x), va = gw_box(u.x, (min(sx, 0.0) - 0.5 * mw) / cell.x, (mw + abs(sx)) / cell.x, f.x), hf = gw_box(u.y, (sy - 0.5 * rw) / cell.y, rw / cell.y, f.y), ha = gw_box(u.y, (min(sy, 0.0) - 0.5 * rw) / cell.y, (rw + abs(sy)) / cell.y, f.y);
  float front = vf + hf - vf * hf, all_ = max(va + ha - va * ha, front), span = w.span > 0.0 && !hall ? gw_box(u.y, 0.0, w.span, f.y) : 0.0;
  bool door = false; float dGy = 0.0, dGx = 0.0, dHalf = 0.5 * (w.cell.x - GL_LOB_PIER);
  if (lob) {
    float pu = w.p.x / w.cell.x, pf = w.f.x / w.cell.x, pw = GL_LOB_PIER / w.cell.x, px = full ? -GL_LOB_PIER_D * s.x / w.cell.x : 0.0, bay = floor(pu);
    float y0_ = P.y - w.p.y, storey = floor(w.p.y / cell.y), rise = 0.0; { vec2 e0 = P.xz + w.n.xz * 1.0 - w.T.xz * (fract(pu) * w.cell.x); rise = max(tr_ground(e0, y0_), tr_ground(e0 + w.T.xz * w.cell.x, y0_)) - y0_; if (rise < GL_LOB_RISE) rise = 0.0; }   // (the pavement at the bay's two ends)
    float left_ = (storey + 1.0) * cell.y - rise, bar_ = GL_LOB_TRANSOM + (storey < 0.5 ? rise : 0.0); bool blind = rise > 0.0 && left_ - GL_LOB_PLINTH < GL_LOB_LEAST;
    if (cell.y > 4.3 && cell.y - bar_ > 0.5) { float tr = gw_box(u.y, (bar_ - 0.05 + sy) / cell.y, 0.10 / cell.y, f.y); front = max(front, tr); all_ = max(all_, tr); }
    float pier = gw_box(pu, px - 0.5 * pw, pw, pf), pside = gw_box(pu, min(px, 0.0) - 0.5 * pw, pw + abs(px), pf), foot_ = clamp((GL_LOB_PLINTH - w.up) / max(w.f.y, 1e-3) + 0.5, 0.0, 1.0); if (rise > 0.0) foot_ = blind ? 1.0 : max(foot_, clamp((rise + GL_LOB_PLINTH - w.p.y) / max(w.f.y, 1e-3) + 0.5, 0.0, 1.0));
    if (!blind && left_ > GL_LOB_DOOR_H + 0.2 && bay > 0.5 && w.cell.x > 2.6 && w.f.x < 0.25 && mod(bay + floor(w.house * 97.0) + floor(atan(w.n.x, w.n.z) * 4.0), GL_LOB_DOORS) < 0.5) {   // (its floor is the pavement in front of its middle)
      dGx = (fract(pu) - 0.5) * w.cell.x; vec3 at = P - w.T * dGx; dGy = P.y - tr_ground(at.xz + w.n.xz * 1.6, P.y - w.p.y); door = abs(dGx) < dHalf && dGy < GL_LOB_DOOR_H && w.p.y - dGy > -0.6;
    }
    front = max(front, max(pier, foot_)); all_ = max(all_, max(pside, foot_)); if (door) { front = 0.0; all_ = 0.0; }
  }
  // the mirror
  vec2 lean = ((vec2(h0, h1) - 0.5) * 2.0 * GL_TILT + (q - 0.5) * 2.0 * GL_BOW * (0.35 + h2)) * k; float swing = 2.0 * (GL_TILT + GL_BOW), lod = (1.0 - k) * log2(1.0 + swing * 325.0);   // (panes too small to see: the sky they scatter, blurred that much)
  vec3 np = normalize(w.n + w.T * lean.x + w.B * lean.y), r = reflect(-v, np); if (dot(r, w.n) < 0.02) r = normalize(r + w.n * (0.03 - dot(r, w.n)));
  float f0 = hall ? 0.10 : w.coat, F = f0 + (1.0 - f0) * pow(1.0 - nv, 5.0), gm = max(max(w.glass.r, w.glass.g), max(w.glass.b, 0.02)); vec3 tint = mix(vec3(1.0), w.glass / gm, hall ? 0.1 : GL_TINTED) * (1.0 + GL_TONE * (h2 - 0.5) * 2.0 * k);
  vec3 mir = gw_mirror(P + w.n * 0.15, r, lod, max(w.f.x, w.f.y) * 0.002 + swing * (1.0 - k)) * tint, amb = tr_ambient(P, w.n); float sunN = max(dot(w.n, tr_sunDir), 0.0);
  // what is behind it
  vec3 through = (w.glass / gm * 0.55 + 0.25) * clamp(0.2 + 5.0 * gm, 0.3, 1.0), in_ = w.glass * amb * 0.16 + 0.018 * amb; vec2 mid = (q - 0.5) * cell;
  if (hall) {
    float lit = mix(GL_HALL_DAY, GL_HALL_NIGHT, night_) * tr_roomLamp(), n_ = max(floor(GL_LOBBY_W / cell.x + 0.5), 1.0), bay = floor(u.x / n_), W_ = n_ * cell.x, rows = cell.y < GL_LOBBY_LOW ? 2.0 : 1.0, own = fract(w.house * 13.7 + 0.31); vec4 rm = vec4(vec3(0.42, 0.40, 0.37), 0.01);
    if (full && k > 0.0) rm = mix(rm, gw_lobby(v, w.n, w.T, w.B, vec2((u.x - (bay + 0.5) * n_) * cell.x, (u.y - floor(u.y / rows) * rows) * cell.y), 0.5 * W_, rows * cell.y, own, tr_hash(vec2(bay + w.key, face)), max(w.f.x, w.f.y)), k);
    in_ = vec3(1.0, 0.90, 0.76) * lit * (rm.rgb * GL_LOBBY_LIT + 5.0 * rm.a) + rm.rgb * 0.16 * amb; through = vec3(0.9);
  } else {
    float down = h1 < 0.5 ? h3 : h0, whole = step(0.35, w.blinds), bl = step(h2, w.blinds) * max(whole, smoothstep(-0.02, 0.02, q.y - (0.95 - 0.75 * floor(down * 5.0) / 4.0))); bl = mix(w.blinds * mix(0.55, 1.0, whole), bl, k);
    float late = h4 > 1.0 - GL_WHOLE ? 0.94 : h4 < GL_HOME ? 0.04 : GL_LATE * mix(0.4, 1.9, fract(h4 * 7.7)), on_ = mix(late, step(fract(h3 * 7.31), late), k) * night_, day = mix(GL_DAYLIT, step(fract(h3 * 3.7), GL_DAYLIT), k) * (1.0 - night_); vec2 rm = vec2(0.55, 0.13);
    if (full && k > 0.0 && on_ + day > 0.01) rm = mix(rm, gw_room(v, w.n, w.T, w.B, mid, vec2(1.6 * cell.x, 0.5 * cell.y), 5.5, h3), k);
    vec3 lamp = mix(vec3(1.0, 0.78, 0.52), vec3(0.86, 0.94, 1.0), step(0.6, fract(h4 * 5.1 + 0.3 * step(0.8, h3)))) * tr_roomLamp() * (0.6 + 0.8 * fract(h3 * 13.0));
    in_ = in_ * (1.0 - bl) + bl * w.blind * (amb * 0.62 + tr_sun * sunN * 0.22) + lamp * (on_ * GL_LAMP + day * GL_DAYLAMP) * mix(rm.x + 5.0 * rm.y, 0.55, bl);
  }
  vec3 c = tr_behind(in_ * through, vec4(amb, 0.0), 1.0) * (1.0 - F) + mir * F; if (max(dot(r, tr_sunDir), 0.0) > 0.999) c += tr_sun * tr_sunSeen(P, w.n, false) * smoothstep(0.9993, 0.9999, dot(r, tr_sunDir)) * 40.0 * F * k;
  if (span > 0.002 || all_ > 0.002 || plant) {
    float sh = sunN > 0.0 && dot(tr_sun, vec3(1.0)) > 0.003 ? tr_sunSeen(P, w.n, true) : 0.0, across = max(dot(w.T * sign(s.x), tr_sunDir), 0.0); vec3 shone = amb + tr_sun * sunN * sh, gloss = mir / max(tint, vec3(0.2)) * (0.10 + 0.5 * pow(1.0 - nv, 4.0));
    vec3 sp = w.glass * 0.55 * shone * (1.0 - F * GL_DULL) + mir * F * GL_DULL; c = mix(c, sp, span);
    if (plant) { float slat = gw_box(pos.y / 0.24, 0.0, 0.42, w.f.y / 0.24); c = w.metal * shone * mix(0.62, 0.10, slat); }
    float sunA = nv > 0.0 ? across * sh * step(0.02, sunN) : 0.0; vec3 fr = w.metal * shone + gloss, side = w.metal * (amb * 0.62 + tr_sun * sunA); c = c * (1.0 - all_) + side * (all_ - front) + fr * front;   // (the front lies over its own side)
  }
  if (door) {   // the entrance: a box let into the wall, met by the eye's ray; two glass leaves and side lights at its back
    float x2 = dGx - GL_LOB_DEEP * s.x, y2 = dGy - GL_LOB_DEEP * s.y; vec3 lamp = vec3(1.0, 0.80, 0.55) * (GL_LOB_LAMP * night_ * tr_roomLamp()), room_ = amb * 0.55 + lamp * 0.25; vec3 got;
    float ty = s.y < 0.0 ? (GL_LOB_DOOR_H - dGy) / max(-s.y, 1e-3) : dGy / max(s.y, 1e-3), tx = (dHalf + dGx * sign(s.x)) / max(abs(s.x), 1e-3);
    if (min(tx, ty) < GL_LOB_DEEP) {
      if (tx < ty) got = w.metal * room_; else if (s.y < 0.0) { vec2 g = vec2(dGx - ty * s.x, ty - 0.5 * GL_LOB_DEEP); got = w.metal * room_ * 0.8 + lamp * 0.8 * smoothstep(0.13, 0.09, length(vec2(abs(g.x) - 0.7, g.y))); } else got = vec3(0.22, 0.21, 0.20) * room_;
    } else {
      float ax = abs(x2), e = max(w.f.x, w.f.y) + 0.004; float bar = max(1.0 - smoothstep(0.03, 0.03 + e, abs(ax - GL_LOB_LEAF)), max(1.0 - smoothstep(0.035, 0.035 + e, ax), max(1.0 - smoothstep(0.12, 0.12 + e, y2), max(1.0 - smoothstep(0.05, 0.05 + e, abs(y2 - 2.25)), smoothstep(GL_LOB_DOOR_H - 0.07 - e, GL_LOB_DOOR_H - 0.07, y2)))));
      float pull = (1.0 - smoothstep(0.014, 0.014 + e, abs(ax - 0.13))) * (1.0 - smoothstep(0.35, 0.35 + e, abs(y2 - 1.1))); got = mix(c * 0.85, w.metal * 0.7 * room_ + mir * 0.05, bar); got = mix(got, vec3(0.45) * room_ + mir * 0.25, pull);
    }
    c = mix(got, c, smoothstep(0.12, 0.25, w.f.x));
  }
  return c;
}
