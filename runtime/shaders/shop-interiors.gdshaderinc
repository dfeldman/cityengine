// shop-interiors.gdshaderinc -- the room behind a shop window. Written by hand since 2026-12 (it was generated from src/render/shop-interiors.ts: do not regenerate it).
// The rooms are Cycles renders (tools/shop-interiors), three layers each, all seen from one point SHOP_ROOM_D / SHOP_K in front of the glass, so (x, y, z) of the
// room's box (x, y -1..1, z 0..1 into it) lies at (x, y) / (1 + SHOP_K z) in every layer: 0 the shell and what stands against it, 1 what stands free, 2 the window's
// display. shopAux holds how deep each lies; a ray walks through the three and takes the first thing it meets, so furniture stands clear of the walls.
// The numbers below can be changed without compiling: shader.shop-interiors.<CONST> in runtime/tune/shaders.conf.
// Light comes in two parts, the lamps' and the window's: shopTex layer 0 alpha and shopAux alpha say how much of the picture is daylight.
uniform sampler2DArray shopTex : filter_linear_mipmap, repeat_disable;   // room * 3 + layer: rgb; alpha: 0 the daylight's share, 1 and 2 where there is something
uniform sampler2DArray shopAux : filter_linear_mipmap, repeat_disable;   // room: depth of layer 0, 1, 2; the daylight's share of layer 1
// x, z, room, half-width (metres along the wall); room < 0 = unused
uniform vec4 shopFronts[24];
// 128 rooms to draw a nameless shop from, as often as its trade turns up (geo/shop_interiors.hpp pickTable)
uniform vec4 shopPick[32];
// first room and how many: flats; offices; lobbies and malls (first, count; count 0 = none)
uniform vec4 shopHomes;
uniform vec4 shopHalls;
uniform vec4 shopSlots[20];   // geo/room_slots.hpp: the room behind a window numbered SLOT_FIRST and up: room * 16 + who lights it * 4 + side
const float SHOP_IM_FAR = 70.0;
const float SHOP_ROOM_H = 3.400;
const float SHOP_ROOM_D = 6.000;
const float SHOP_K = 1.400;
// the walk into the room: steps, how they crowd toward the glass (1 = even), how far off (of the depth) still counts as a hit
const int SHOP_STEPS = 18;
const float SHOP_STEP_POW = 1.25;
const float SHOP_HIT = 0.03;
// past this distance (m) a room is flat enough for a third of the steps
const float SHOP_FAR_STEPS = 26.0;
// the daylight's share of the window's display
const float SHOP_SHARE2 = 0.62;
// an unsigned shopfront's shops, metres along the wall
const float SHOP_SEG = 5.0;
// a signed shop's room: at least and at most this wide; narrower than SHOP_W_KEEP the picture keeps that width and is cut by the walls; wider than SHOP_W_SPLIT it is two
const float SHOP_W_MIN = 3.2;
const float SHOP_W_MAX = 8.0;
const float SHOP_W_KEEP = 4.2;
const float SHOP_W_SPLIT = 6.6;
// -1 flips the rooms left for right (each room is flipped or not by its own dice as well)
const float SHOP_MIRROR = 1.0;
// texels a pixel per metre of distance, roughly: lod = log2(depth * this)
const float SHOP_LOD_K = 0.13;
// the lamps: by day, after dark, and what is left on in a closed shop
const float SHOP_LAMP_DAY = 0.72;
const float SHOP_LAMP_NIGHT = 0.42;
const float SHOP_CLOSED = 0.05;
// by day a shop's lamps burn at a level in this range, and this share of shops is dark
const float SHOP_LIT_MIN = 0.35;
const float SHOP_LIT_MAX = 1.6;
const float SHOP_DARK_DAY = 0.08;
// what comes in at the window: of the sky's light on the face, and of the sun's
const float SHOP_DAY = 3.3;   // the daylight in the pictures, x what tr_room (traced.gdshaderinc) lets in
// odds a shop is open after dark
const float SHOP_OPEN_NIGHT = 0.7;
// odds a flat's light is on after dark, and how bright (a living room, not a shop)
const float SHOP_HOME_ON = 0.5;
const float SHOP_HOME_NIGHT = 0.6;
const float SHOP_HOME_DAY = 0.25;
// odds of sheers at a flat's window, and how much of the room they hide
const float SHOP_HOME_SHEER = 0.35;
const float SHOP_HOME_SHEER_K = 0.6;
const float SHOP_HOME_LIT = 0.55;      // of the windows with a room (shopSlots): homes with the light on after dark
const float SHOP_WORK_LIT = 0.5;       // offices, gyms
const float SHOP_SCHOOL_LIT = 0.12;    // schools, libraries, museums
const float SHOP_NIGHT_SHEER = 0.45;   // the soft curtain drawn before a lit home
const float SHOP_SLOT_NIGHT = 2.6;    // a lit room upstairs beside the lit blinds round it, which are drawn far brighter than a shop's walls
const float SHOP_HALL_NIGHT = 2.4;    // the same of a theatre's or a mall's hall
const float SHOP_HALF = 0.5;           // a room seen by two windows: how far each stands from its middle (of half the room)
const float SHOP_WIN_Z = 0.03;         // the curtain at the glass: this far in (of the room's depth)
const float SLOT_FIRST = 48.0;
const float SHOP_HALL_W = 12.0;
const float SHOP_HALL_H = 8.5;
const float SHOP_HALL_D = 15.0;
// an atlas cell this tall (m) at the building's base is a hall's glass (a lobby, a mall), not a shop's
const float SHOP_HALL_CELL = 4.5;
// the depth behind a wall (m) that gets a shop or flat room (squashed to fit, down to half its depth), and a hall
const float SHOP_MIN_D = 3.0;
// a room drawn this much shallower than the building, for its back wall
const float SHOP_BACK = 0.3;
const float SHOP_HALL_MIN_D = 11.0;
// ...if its foot is within this of the building's foot (m)
const float SHOP_HALL_BASE = 1.5;
// the share of upper-storey windows that show a flat, the room width a pane looks into (m), its sill height (m)
const float SHOP_UPPER = 0.025;
// the share of an office tower's panes (tinted or coated glass) that show the office
const float SHOP_UPPER_OFFICE = 0.04;
const float SHOP_UPPER_W = 4.0;
const float SHOP_SILL = 0.9;

float shopPart(vec3 a, int l) { return l == 0 ? a.x : l == 1 ? a.y : a.z; }
vec2 shopUV(vec3 p) { float w = 0.5 / (1.0 + SHOP_K * p.z); return vec2(0.5 + p.x * w, 0.5 - p.y * w); }
// ---- a shop's own colours on a photographed room (geo/shop_theme.hpp: the palettes, the packing). What each room is made of: shopLooks[room * 2] wall, floor, panelling, seats, as 0xrrggbb + 1
// (0: it has none); [room * 2 + 1].x the lamps' colour. A pixel takes the shop's colour where it lies on that surface and still has the surface's own colour: pictures, goods and tables stay.
uniform vec4 shopLooks[320];
const vec3 SHOP_WALLS[15] = vec3[](vec3(0.863, 0.761, 0.578), vec3(0.687, 0.392, 0.042), vec3(0.527, 0.144, 0.065), vec3(0.332, 0.023, 0.016), vec3(0.102, 0.010, 0.018), vec3(0.716, 0.392, 0.352), vec3(0.347, 0.434, 0.323), vec3(0.018, 0.061, 0.042), vec3(0.392, 0.631, 0.503), vec3(0.392, 0.578, 0.687), vec3(0.028, 0.133, 0.168), vec3(0.018, 0.037, 0.102), vec3(0.479, 0.468, 0.434), vec3(0.034, 0.037, 0.042), vec3(0.839, 0.823, 0.776));
const vec3 SHOP_FLOORS[7] = vec3[](vec3(0.527, 0.296, 0.127), vec3(0.153, 0.058, 0.022), vec3(0.392, 0.102, 0.045), vec3(0.323, 0.323, 0.314), vec3(0.745, 0.687, 0.578), vec3(0.144, 0.254, 0.188), vec3(0.068, 0.080, 0.098));
const vec3 SHOP_SEATS[15] = vec3[](vec3(0.434, 0.012, 0.012), vec3(0.102, 0.007, 0.009), vec3(0.687, 0.162, 0.023), vec3(0.687, 0.314, 0.023), vec3(0.807, 0.527, 0.030), vec3(0.144, 0.144, 0.030), vec3(0.023, 0.102, 0.051), vec3(0.254, 0.527, 0.392), vec3(0.014, 0.144, 0.162), vec3(0.023, 0.102, 0.323), vec3(0.013, 0.025, 0.080), vec3(0.687, 0.279, 0.352), vec3(0.807, 0.776, 0.716), vec3(0.392, 0.188, 0.065), vec3(0.012, 0.012, 0.013));
const float SHOP_TINT_TOP = 1.7;   // a recoloured surface is at most this many times its new colour
const float SHOP_CLEAR_Z = 0.16;   // a room without its window display: the floor under that was dark, so the nearest this much shows what lies behind it
const float SHOP_TOLD_DAY = 1.35;  // by day a real shop's room is brighter than the street in shade
vec3 shopHex(float c) { c -= 1.0; float r = floor(c / 65536.0), g = floor((c - r * 65536.0) / 256.0); return tr_lin(vec3(r, g, c - r * 65536.0 - g * 256.0) / 255.0); }
float shopIs(vec3 c, vec3 a, vec3 l, float lo, float hi) { vec3 r = c / (a + 0.015); return 1.0 - smoothstep(lo, hi, length(r / max(max(r.r, max(r.g, r.b)), 1e-4) - l)); }
vec3 shopDye(vec3 c, float k, vec3 to, vec3 a) { return mix(c, min(c * to / (a + 0.015), to * SHOP_TINT_TOP), k); }
// c: a pixel of the room's picture, p where it lies in the box, shell: of its walls or what stands against them (else of what stands free)
vec3 shopTint(vec3 c, vec3 p, float room, int theme, bool shell) {
  int i = int(room + 0.5) * 2; if (i > 222) return c;
  vec4 q = shopLooks[i]; int w = theme & 15, f = (theme >> 4) & 7, s = (theme >> 7) & 15;
  vec3 l = mix(vec3(1.0, 0.86, 0.7), shopHex(shopLooks[i + 1].x), 0.6);
  float fl = shell ? 1.0 - smoothstep(-0.96, -0.92, p.y) : 0.0, wl = shell ? max(smoothstep(0.94, 0.965, abs(p.x)), smoothstep(0.965, 0.98, p.z)) * (1.0 - fl) * (1.0 - smoothstep(0.93, 0.96, p.y)) : 0.0;
  float low = q.z > 0.5 ? 1.0 - smoothstep(-0.36, -0.33, p.y) : 0.0; vec3 o = c;
  if (w > 0) { vec3 a = shopHex(q.x); o = shopDye(o, wl * (1.0 - low) * shopIs(c, a, l, 0.35, 0.6), SHOP_WALLS[w - 1], a); }
  if (f > 0) { vec3 a = shopHex(q.y); o = shopDye(o, fl * shopIs(c, a, l, 0.35, 0.6), SHOP_FLOORS[f - 1], a); }
  if (s > 0) {
    if (low > 0.0 && (theme & 2048) != 0) { vec3 a = shopHex(q.z); o = shopDye(o, wl * low * shopIs(c, a, l, 0.4, 0.65), SHOP_SEATS[s - 1] * 0.6, a); }
    if (q.w > 0.5) { vec3 a = shopHex(q.w); o = shopDye(o, (1.0 - fl) * (1.0 - wl) * smoothstep(-0.92, -0.88, p.y) * (1.0 - smoothstep(-0.3, -0.25, p.y)) * shopIs(c, a, l, 0.2, 0.4), SHOP_SEATS[s - 1], a); }
  }
  return o;
}
// The room along a view ray: box in its own units (x, y -1..1, z 0..1), from o at the glass. Linear light: what the lamps give, and in `day` what the window gives,
// each as the picture stores it; shopLevel says how strong the lamps are.
vec3 shopRoomRayAt(vec3 o, vec3 v, float room, float rid, float lod, int top, int theme, float from, out vec3 day) {   // from: of the depth, where the ray comes in (a pane set back at the end of a shop's entrance); o: where it would cross the front
    // theme: the shop's own colours (shopTint), 0 none
  float flip = fract(rid * 29.7) < 0.5 ? -1.0 : 1.0; o.x *= flip; v.x *= flip;
  float sx = v.x > 0.0 ? (1.0 - o.x) / v.x : v.x < 0.0 ? (-1.0 - o.x) / v.x : 1e9;
  float sy = v.y > 0.0 ? (1.0 - o.y) / v.y : v.y < 0.0 ? (-1.0 - o.y) / v.y : 1e9;
  float zEnd = min(min(sx, sy) * v.z, 1.0), alod = max(lod - 1.0, 0.0), left = 1.0, zp = from; zEnd = max(zEnd, from + 0.001);
  vec3 dir = v / v.z, lamp = vec3(0.0), sp = vec3(from) - textureLod(shopAux, vec3(shopUV(o + dir * from), room), alod).rgb; day = vec3(0.0);
  int n = vDepth > SHOP_FAR_STEPS ? SHOP_STEPS / 3 : SHOP_STEPS; float z0 = zEnd;
  for (int i = 1; i <= n; i++) {
    float z = mix(from, zEnd, pow(float(i) / float(n), SHOP_STEP_POW));
    vec3 s = vec3(z) - textureLod(shopAux, vec3(shopUV(o + dir * z), room), alod).rgb;
    for (int l = top; l >= 0; l--) {
      float a = shopPart(sp, l), b = shopPart(s, l); if (a > 0.0 || b <= 0.0 || left < 0.02) continue;
      float zc = mix(zp, z, a / (a - b)); vec2 uv = shopUV(o + dir * zc); vec4 q = textureLod(shopAux, vec3(uv, room), alod); float off = zc - shopPart(q.rgb, l);   // where it goes behind the surface, if that is a surface and not an edge
      float zd = clamp(zc - off, zp, z); if (abs(off) > SHOP_HIT) { uv = shopUV(o + dir * zd); q = textureLod(shopAux, vec3(uv, room), alod); if (abs(zd - shopPart(q.rgb, l)) > SHOP_HIT) continue; }
      if (l == 0) { z0 = zd; i = n; break; }
      vec4 c = textureLod(shopTex, vec3(uv, room * 3.0 + float(l)), lod); vec3 k = tr_lin(c.rgb); if (theme > 0 && l == 1) k = shopTint(k, o + dir * zd, room, theme, false); k *= c.a * left; float sh = l == 1 ? q.a : SHOP_SHARE2;
      lamp += k * (1.0 - sh); day += k * sh; left *= 1.0 - c.a;
    }
    sp = s; zp = z;
  }
  if (left > 0.02) {
    vec3 p = o + dir * z0; if (theme >= 4096 && p.z < SHOP_CLEAR_Z) p.z = SHOP_CLEAR_Z + (SHOP_CLEAR_Z - p.z) * 0.5;
    vec4 c = textureLod(shopTex, vec3(shopUV(p), room * 3.0), lod); vec3 k = tr_lin(c.rgb); if (theme > 0) k = shopTint(k, p, room, theme, true); k *= left; lamp += k * (1.0 - c.a); day += k * c.a; }
  return lamp;
}
vec3 shopRoomRayN(vec3 o, vec3 v, float room, float rid, float lod, int top, int theme, out vec3 day) { return shopRoomRayAt(o, v, room, rid, lod, top, theme, 0.0, day); }
vec3 shopRoomRay(vec3 o, vec3 v, float room, float rid, float lod, out vec3 day) { return shopRoomRayN(o, v, room, rid, lod, 2, 0, day); }
// the room behind this window by its number: x the room (-1: none), y who lights it, z the side (0 middle, 1 and 2 its halves, 3 a hall)
vec3 shopSlot() {
  int s = int(windowNo() - SLOT_FIRST + 0.5); if (windowNo() < SLOT_FIRST - 0.5 || s >= 80) return vec3(-1.0, 0.0, 0.0);
  vec4 q = shopSlots[s / 4]; int c = s % 4; float a = c == 0 ? q.x : c == 1 ? q.y : c == 2 ? q.z : q.w; if (a < 0.0) return vec3(-1.0, 0.0, 0.0);
  float r = floor(a / 16.0), b = a - r * 16.0, w = floor(b / 4.0); return vec3(r, w, b - w * 4.0);
}
// how strong a room's lamps burn: by day most shops are lit, after dark open ones
float shopLevel(float rid) { return mix(fract(rid * 13.3) < SHOP_DARK_DAY ? 0.0 : SHOP_LAMP_DAY * mix(SHOP_LIT_MIN, SHOP_LIT_MAX, fract(rid * 7.7)), rid < SHOP_OPEN_NIGHT ? SHOP_LAMP_NIGHT * (0.9 + 0.2 * fract(rid * 7.7)) : SHOP_CLOSED, night); }
// shop-interiors.ts:138
// the wall's frame at this pixel: its outward normal flat (nh) and the way along it (t)
void shopFrame(vec3 n, out vec3 nh, out vec3 t) {
  nh = normalize(vec3(n.x, 0.0, n.z) + vec3(1e-5, 0.0, 0.0));
  t = vec3(-nh.z, 0.0, nh.x) * SHOP_MIRROR;
}
// shop-interiors.ts:143
// An integer hash to 0..1: fract(sin(x)) loses its bits at world-sized arguments in float32 and repeats
float shopHash(float a, float b) {
  uvec2 q = uvec2(ivec2(int(a), int(b)));
  uint h_l = q.x * 1664525u + q.y * 22695477u + 1013904223u;
  h_l ^= h_l >> 16u; h_l *= 2246822519u; h_l ^= h_l >> 13u; h_l *= 3266489917u; h_l ^= h_l >> 16u;
  return float(h_l & 0xffffffu) / 16777216.0;
}
// shop-interiors.ts:151
// a room needs a building at least this wide behind the glass (roomD() - 1, the depth behind this wall; 0 = not known)
// (within SHOP_CORNER of a building's corner there is no way to know what is round it: a shallow room)
const float SHOP_CORNER_D = 2.4;
float shopFits(float need) { return paneClosed() ? step(need, SHOP_MIN_D) : roomD() < 0.5 || roomD() - 1.0 >= need ? 1.0 : 0.0; }
// shop-interiors.ts:153
// how deep a room is drawn: the traced depth, squashed to fit a shallower building (less SHOP_BACK for its back wall)
float shopRoomD() { return paneClosed() ? SHOP_CORNER_D : roomD() < 0.5 ? SHOP_ROOM_D : clamp(roomD() - 1.0 - SHOP_BACK, 0.5 * SHOP_ROOM_D, SHOP_ROOM_D); }
// shop-interiors.ts:154
float shopFade() { return (1.0 - smoothstep(SHOP_IM_FAR * 0.75, SHOP_IM_FAR, vDepth)) * shopFits(SHOP_MIN_D); }
// shop-interiors.ts:155
float shopLod() { return clamp(log2(max(vDepth * SHOP_LOD_K, 1e-3)), 0.0, 8.0); }
// which wall, for the draw: the building's seed (where the wall stands, to a metre, flips from pixel to pixel for walls that stand on a rounding edge)
float shopWall() { return floor(vFoot.y * 9973.0 + 0.5); }
// the signed shop by this window: its room, where its middle is along the wall and how wide it is; -1: none
float shopSigned(vec3 pc, vec3 nh, vec3 t, inout float centre, inout float width, out vec2 key) {
  key = vec2(0.0);
  float room = -1.0, best = 1e9;
  for (int i = 0; i < 24; i++) {
    vec4 f = shopFronts[i];
    if (f.z < 0.0) continue;
    vec2 d = pc.xz - f.xy;
    float off = abs(dot(d, nh.xz)), along = dot(d, t.xz);
    float hw = clamp(f.w, SHOP_W_MIN * 0.5, SHOP_W_MAX * 0.5);
    float far = abs(along) + 0.01 * f.z + 0.1 * off;   // (of names that overlap the one whose middle is nearest: the list's order changes with the eye)
    if (off < 1.6 && abs(along) < hw && far < best) { best = far; room = f.z; centre = dot(f.xy, t.xz); width = 2.0 * hw; key = floor(f.xy * 4.0); }
  }
  return room;
}
// shop-interiors.ts:158
// The room behind a shop window at this pixel: rgb, and in w how much of it to use (0 past SHOP_IM_FAR).
vec4 shopInterior(vec3 view, vec3 n, float footH, vec3 pc, out vec3 day) {
  day = vec3(0.0);
  float k = shopFade();
  if (k <= 0.0) return vec4(0.0);
  vec3 nh, t;
  shopFrame(n, nh, t);
  // which shop: decided at the pane's centre (pc), so a shop boundary never splits a pane; where in the room: this pixel
  float s = dot(vWorld.xz, t.xz), sc = dot(pc.xz, t.xz);
  float wallId = shopWall();
  vec2 key; float centre = 0.0, width = SHOP_SEG, trade = shopSigned(pc, nh, t, centre, width, key);
  if (trade < 0.0) {
    float seg = floor(sc / SHOP_SEG);
    centre = (seg + 0.5) * SHOP_SEG; key = vec2(seg, wallId * 31.0 + 17.0);
    int r = int(shopHash(seg, wallId) * 127.99);
    vec4 four = shopPick[r / 4]; int c = r % 4; trade = c == 0 ? four.x : c == 1 ? four.y : c == 2 ? four.z : four.w;
  }
  float half_ = 0.0;   // a wide shop: two rooms side by side, the one the other's mirror (by the pixel, a wall between them: a shop's middle pane has its centre right on the line)
  if (width > SHOP_W_SPLIT) { half_ = s < centre ? -1.0 : 1.0; width *= 0.5; centre += half_ * width * 0.5; }
  float rid = shopHash(key.x + trade * 7919.0, key.y), side = half_ < 0.0 ? -1.0 : 1.0;
  width = max(width, SHOP_W_KEEP);
  vec3 o = vec3(clamp((s - centre) * side / (width * 0.5), -0.99, 0.99), clamp(footH / SHOP_ROOM_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
  vec3 v = vec3(dot(view, t) * side / (width * 0.5), view.y / (SHOP_ROOM_H * 0.5), max(dot(view, -nh), 0.02) / shopRoomD());
  vec3 lamp = shopRoomRay(o, v, trade, rid, shopLod(), day) * shopLevel(rid);
  return vec4(lamp, k);
}
// The room of a shopfront drawn by geo/shopfront.hpp: the pane itself says which (told.x: 10 + the room), how far this pixel is from the shop's middle (told.y, m) and
// over its floor (told.z, m); wide: the shop's width (m), rid: its number. Past SHOP_TOLD_FAR the room is its own mean colour.
const float SHOP_TOLD_FAR = 90.0;
const float SHOP_TOLD_NIGHT = 1.35;   // these are the street's lamps: brighter than the rooms upstairs
// (wide carries the shop's colours too: geo/shop_theme.hpp themedWide)
vec3 shopTold(vec3 view, vec3 n, vec3 told, float wide, float rid, out vec3 day) {
  int theme = int(floor(wide / 32.0 + 0.001)); wide -= 32.0 * float(theme);
  float room = floor(told.x - 10.0 + 0.5), k = 1.0 - smoothstep(SHOP_TOLD_FAR * 0.75, SHOP_TOLD_FAR, vDepth), lev = shopLevel(rid) * mix(SHOP_TOLD_DAY, SHOP_TOLD_NIGHT, night);
  vec4 m = textureLod(shopTex, vec3(0.5, 0.55, room * 3.0), 7.0); vec3 lamp = tr_lin(m.rgb) * (1.0 - m.a); day = tr_lin(m.rgb) * m.a;
  if (k > 0.0) {
    vec3 nh, t; shopFrame(n, nh, t);
    float x = told.y, side = 1.0, w = wide; if (dot(t, vec3(-nh.z, 0.0, nh.x)) < 0.0) x = -x;   // (told.y runs along the wall, t may run against it)
    if (w > SHOP_W_SPLIT) { side = x < 0.0 ? -1.0 : 1.0; w *= 0.5; x -= side * w * 0.5; }
    w = max(w, SHOP_W_KEEP);
    float hh = SHOP_ROOM_H, dd = shopRoomD(); if (shopHalls.y > 0.5 && room > shopHalls.x - 0.5 && room < shopHalls.x + shopHalls.y - 0.5) { x = told.y * (dot(t, vec3(-nh.z, 0.0, nh.x)) < 0.0 ? -1.0 : 1.0); side = 1.0; w = SHOP_HALL_W; hh = SHOP_HALL_H; dd = SHOP_HALL_D; }   // (a lobby keeps its true size, however small the door one looks through)
    vec3 o = vec3(clamp(x * side / (w * 0.5), -0.99, 0.99), clamp(told.z / hh * 2.0 - 1.0, -0.99, 0.99), 0.0);
    vec3 v = vec3(dot(view, t) * side / (w * 0.5), view.y / (hh * 0.5), max(dot(view, -nh), 0.02) / dd);
    float from = clamp((told.x - 10.0 - room) * 4.0 / dd, 0.0, 0.8); o.xy -= v.xy / v.z * from;   // (the red's fraction: a quarter of the metres the pane is set back)
    vec3 d2; vec3 l2 = shopRoomRayAt(o, v, room, rid, shopLod(), theme >= 4096 ? 1 : 2, theme, from, d2); lamp = mix(lamp, l2, k); day = mix(day, d2, k);
  }
  return lamp * lev;
}
// shop-interiors.ts:190
// The hall behind a tall glazed ground storey: one per SHOP_HALL_W of wall, a lobby or a mall by its hash.
vec4 shopHall(vec3 view, vec3 n, float footH, vec3 pc, out vec3 day) {
  day = vec3(0.0);
  float k = shopFade();
  vec3 slot = shopSlot(); bool given = slot.z > 2.5;   // (given: the building has its hall here, so a shallow or corner pane shows it less deep, never a guessed shop)
  if (k <= 0.0 || !given && (shopHalls.y < 0.5 || shopFits(SHOP_HALL_MIN_D) < 0.5)) return vec4(0.0);
  float deep = !given || roomD() < 0.5 ? SHOP_HALL_D : paneClosed() ? SHOP_CORNER_D : clamp(roomD() - 1.0 - SHOP_BACK, SHOP_CORNER_D, SHOP_HALL_D);
  vec3 nh, t;
  shopFrame(n, nh, t);
  vec2 kk; float sc0 = 0.0, sw0 = 0.0; if (shopSigned(pc, nh, t, sc0, sw0, kk) >= 0.0) return vec4(0.0);   // a shop with its name up is that shop, however tall its storey
  float s = dot(vWorld.xz, t.xz), sc = dot(pc.xz, t.xz);
  float wallId = shopWall();
  float seg = floor(sc / SHOP_HALL_W);
  float centre = (seg + 0.5) * SHOP_HALL_W;
  float r = shopHash(seg, wallId);
  if (!given && windowNo() > 0.5) return vec4(0.0);   // (only a landmark's glass, which has no number, draws by lot)
  float trade = slot.z > 2.5 ? slot.x : shopHalls.x + floor(r * shopHalls.y * 0.999);
  float rid = fract(r * 7.13 + 0.21);
  vec3 o = vec3(clamp((s - centre) / (SHOP_HALL_W * 0.5), -0.99, 0.99), clamp(footH / SHOP_HALL_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
  vec3 v = vec3(dot(view, t) / (SHOP_HALL_W * 0.5), view.y / (SHOP_HALL_H * 0.5), max(dot(view, -nh), 0.02) / deep);
  vec3 lamp = shopRoomRay(o, v, trade, rid, shopLod(), day) * shopLevel(rid);
  if (slot.z > 2.5) lamp *= mix(1.0, SHOP_HALL_NIGHT, night);
  return vec4(lamp, k);
}
// shop-interiors.ts:210
// An upper-storey window that is a flat's (SHOP_UPPER of them, by its seed winR; office: SHOP_UPPER_OFFICE of the office panes): the room behind it, its floor SHOP_SILL under the
// pane's foot, the pane looking into the middle SHOP_UPPER_W of the room. up: 0..1 up the pane, paneM its height (m; worked
// out by the caller, outside any branch, from the derivatives). w = 0 for the rest.
// a window with a room of its own (shopSlots): as below, but one of two may show half the room, the curtain is one flat sheet at the glass and stands before each window,
// and all the windows of a flat agree on the room's hand and lamps (its dice: the room, the storey, the building)
vec4 shopNumbered(vec3 slot, vec3 view, vec3 n, vec3 pc, float up, float paneM, out vec3 day) {
  day = vec3(0.0); float k = shopFade(); if (k <= 0.0) return vec4(0.0);
  vec3 nh, t; shopFrame(n, nh, t); paneM = clamp(paneM, 0.6, 3.0);
  float rid = shopHash(slot.x * 31.0 + floor(pc.y / 2.9), floor(vFoot.y * 64.0 + 0.5)), hw = SHOP_UPPER_W * 0.5, lod = shopLod();
  float x = clamp((dot(vWorld.xz, t.xz) - dot(pc.xz, t.xz)) / hw, -0.49, 0.49), y = clamp((SHOP_SILL + up * paneM) / SHOP_ROOM_H * 2.0 - 1.0, -0.99, 0.99);
  vec3 o = vec3(x + (slot.z < 0.5 ? 0.0 : slot.z < 1.5 ? -SHOP_HALF : SHOP_HALF), y, 0.0);
  vec3 v = vec3(dot(view, t) / hw, view.y / (SHOP_ROOM_H * 0.5), max(dot(view, -nh), 0.02) / shopRoomD());
  vec3 lamp = shopRoomRayN(o, v, slot.x, rid, lod, 1, 0, day);
  vec3 w = vec3(x, y, 0.0) + v / v.z * SHOP_WIN_Z; if (fract(rid * 29.7) < 0.5) w.x = -w.x;
  vec4 c = textureLod(shopTex, vec3(shopUV(w), slot.x * 3.0 + 2.0), lod); vec3 kk = tr_lin(c.rgb) * c.a;
  lamp = lamp * (1.0 - c.a) + kk * (1.0 - SHOP_SHARE2); day = day * (1.0 - c.a) + kk * SHOP_SHARE2;
  float lit = step(rid, slot.y < 0.5 ? SHOP_HOME_LIT : slot.y < 1.5 ? SHOP_WORK_LIT : slot.y < 2.5 ? SHOP_SCHOOL_LIT : SHOP_OPEN_NIGHT);
  if (slot.y < 0.5) {
    lamp *= mix(SHOP_HOME_DAY * step(fract(rid * 17.3), SHOP_HOME_ON), mix(SHOP_CLOSED, SHOP_HOME_NIGHT, lit), night);
    float sh = max(fract(rid * 31.3) < SHOP_HOME_SHEER ? SHOP_HOME_SHEER_K : 0.0, SHOP_NIGHT_SHEER * night * lit); vec3 f = vec3(0.72, 0.69, 0.62) * (0.8 + 0.2 * sin(x * 28.0 + rid * 20.0)) * sh;
    day = day * (1.0 - sh) + f * 0.35; lamp = lamp * (1.0 - sh) + f * 0.3 * SHOP_HOME_NIGHT * lit * night;
  } else lamp *= mix(SHOP_LAMP_DAY * mix(SHOP_LIT_MIN, SHOP_LIT_MAX, fract(rid * 7.7)), mix(SHOP_CLOSED, SHOP_LAMP_NIGHT, lit), night);
  return vec4(lamp * mix(1.0, SHOP_SLOT_NIGHT, night * lit), k);
}
vec4 shopUpper(vec3 view, vec3 n, vec3 pc, float up, float paneM, float winR, bool office, out vec3 day) {
  day = vec3(0.0);
  vec3 slot = shopSlot(); if (slot.x > -0.5 && slot.z < 2.5) return shopNumbered(slot, view, n, pc, up, paneM, day);
  if (!office || windowNo() > 0.5) return vec4(0.0);   // (no other window has a room but a landmark's office glass)
  if (paneClosed() || fract(winR * 61.7) > (office ? SHOP_UPPER_OFFICE : SHOP_UPPER) || (office ? shopHomes.w : shopHomes.y) < 0.5) return vec4(0.0);
  float k = shopFade();
  if (k <= 0.0) return vec4(0.0);
  vec3 nh, t;
  shopFrame(n, nh, t);
  paneM = clamp(paneM, 0.6, 3.0);
  float trade = office ? shopHomes.z + floor(fract(winR * 17.9) * shopHomes.w * 0.999) : shopHomes.x + floor(fract(winR * 17.9) * shopHomes.y * 0.999);
  float rid = fract(winR * 7.31 + 0.37);
  float hw = SHOP_UPPER_W * 0.5;
  vec3 o = vec3(clamp((dot(vWorld.xz, t.xz) - dot(pc.xz, t.xz)) / hw, -0.99, 0.99), clamp((SHOP_SILL + up * paneM) / SHOP_ROOM_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
  vec3 v = vec3(dot(view, t) / hw, view.y / (SHOP_ROOM_H * 0.5), max(dot(view, -nh), 0.02) / shopRoomD());
  vec3 lamp = shopRoomRay(o, v, trade, rid, shopLod(), day); float open = step(rid, SHOP_HOME_ON);
  lamp *= office ? shopLevel(rid) : mix(SHOP_HOME_DAY * open, mix(SHOP_CLOSED, SHOP_HOME_NIGHT, open), night);
  // a flat's sheers, at the glass: soft folds across, lit from outside by day and from the room after dark
  if (!office && fract(rid * 31.3) < SHOP_HOME_SHEER) { vec3 f = vec3(0.72, 0.69, 0.62) * (0.8 + 0.2 * sin(o.x * 14.0 + rid * 20.0)) * SHOP_HOME_SHEER_K; day = day * (1.0 - SHOP_HOME_SHEER_K) + f * 0.35; lamp = lamp * (1.0 - SHOP_HOME_SHEER_K) + f * 0.3 * SHOP_HOME_NIGHT * open * night; }
  return vec4(lamp, k);
}
