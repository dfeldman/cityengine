// the bounced light, a few rays a texel a frame, kept and added to (traced.gdshaderinc tr_ambient reads it)
shader_type canvas_item;
#include "res://shaders/port/traced.gdshaderinc"
uniform sampler2D was : filter_nearest, repeat_disable;   // last frame's
uniform vec4 old0;   // last frame's windows: first cell x, z of each
uniform vec4 step_;  // the frame's number, updates one texel in y, rays, the most frames remembered
// tr_ambient() gives all it reads here the glow of a town's night sky (tr_glow, up to 4.5 times). That is for the sky. Light thrown back by walls came round again and again with it, each turn brighter than the last: a narrow pale street went white.
const float PB_NIGHT = 1.0;   // what of lit walls, shops and lamps is thrown on at night, beside the day's 1
const float SETTLED = 24.0;   // after so many turns a place is asked a third as often
vec3 face(int f) { return f == 0 ? vec3(1.0, 0.0, 0.0) : f == 1 ? vec3(-1.0, 0.0, 0.0) : f == 2 ? vec3(0.0, 1.0, 0.0) : f == 3 ? vec3(0.0, -1.0, 0.0) : f == 4 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 0.0, -1.0); }
bool inSolid(vec2 xz, float y) { uvec4 h, v; ivec3 a; tr_at(xz, h, v, a); return h.y > 0u && (v.w >> 4u) > 7u && y < tr_y(h.y) + 0.2; }
void fragment() {
  ivec2 px = ivec2(int(FRAGCOORD.x), int(b_clip.z > 0.5 ? b_vp.y - FRAGCOORD.y : FRAGCOORD.y)); vec4 last = texelFetch(was, px, 0);
  ivec2 tile = px / 66; int w = tile.x / 6, f = tile.x - w * 6, lev = tile.y; ivec2 i = (px - tile * 66 + 63) & 63; vec4 W = tr_pwin(w); ivec2 org = ivec2(W.xy), c = org + ((i - org) & 63);
  ivec2 po = w == 0 ? ivec2(old0.xy) : ivec2(old0.zw); bool fresh_ = last.a < 0.5 || c.x < po.x || c.y < po.y || c.x >= po.x + 64 || c.y >= po.y + 64;
  float seed = tr_hash(vec2(c) + float(lev * 7 + f * 31) * 1.37); int every = int(step_.y) * (last.a > SETTLED ? 3 : 1);
  // whole blocks take their turn together: the GPU works in groups of neighbours, scattered turns cost it nearly as much as all of them
  float turn_ = tr_hash(vec2(i >> 3) + float(lev * 11 + f * 5 + w * 3) * 2.17);
  if (!fresh_ && int(mod(step_.x + floor(turn_ * 4096.0), float(every))) != 0) { COLOR = last; return; }
  if (!tr_on || W.w < 0.5) { COLOR = vec4(tr_open(face(f)), 0.0); return; }
  vec2 xz = (vec2(c) + 0.5) * W.z; float g = tr_ground(xz, 0.0), y = g + tr_height(lev);
  if (inSolid(xz, y)) {   // inside a house: at its nearest open side instead, else on its roof
    bool ok = false; for (int r = 1; r < 5 && !ok; r++) for (int k = 0; k < 8 && !ok; k++) { float a = float(k) * 0.7853982; vec2 q = xz + vec2(cos(a), sin(a)) * float(r) * W.z * 0.45; if (!inSolid(q, y)) { xz = q; ok = true; } }
    if (!ok) { uvec4 h, v; ivec3 a; tr_at(xz, h, v, a); y = tr_y(h.y) + 1.0; }
  }
  vec3 n = face(f), t = abs(n.y) > 0.5 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0), b = cross(n, t), p = vec3(xz.x, y, xz.y), sum = vec3(0.0); int N = fresh_ ? int(step_.z) * 2 : int(step_.z); float turn = fresh_ ? 0.0 : last.a; vec3 back = mix(vec3(1.0), vec3(PB_NIGHT * TR_FILL) / tr_glow(), smoothstep(0.0, 0.2, tr_night));
  for (int k = 0; k < N; k++) {
    float u1 = fract((float(k) + 0.5) / float(N) + turn * 0.6180340 + seed), u2 = fract(float(k) * 0.7548777 + turn * 0.5698403 + seed * 7.13), r = sqrt(u1), a = 6.2831853 * u2; vec3 d = normalize(t * r * cos(a) + b * r * sin(a) + n * sqrt(max(1.0 - u1, 1e-4)));
    TrHit h = tr_march(p, d, w == 0 ? 220.0 : 600.0); vec3 L = min(tr_hitLight(p, d, h, false, 0.0), vec3(20.0)); if (h.kind != 0 && h.kind != 4) L *= back;
    if (h.thru < 0.99) L = mix(vec3(0.055, 0.085, 0.03) * (tr_sun * 0.45 + tr_open(vec3(0.0, 1.0, 0.0)) * 0.7), L, h.thru); sum += L;
  }
  sum /= float(N); float m = fresh_ ? 1.0 : min(last.a + 1.0, step_.w); COLOR = vec4(mix(fresh_ ? sum : last.rgb, sum, 1.0 / m), m);
}
