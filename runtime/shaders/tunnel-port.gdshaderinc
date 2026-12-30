// tunnel-port.gdshaderinc -- the inside of the street tunnels' tubes (geo/tunnels.hpp, laid by godot/src/layers_port.cpp). Port only: the TS painted them flat, "unlit". The light grid knows no room under a hill,
// so the tube lights itself: its own row of lamps, one every TUN_EVERY metres, and what day comes in at the mouths. UV = (metres along the tube, metres to the nearer mouth), UV2 = (metres off the middle, metres over the floor).
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./wet-seep.gdshaderinc"
uniform float tunHalf = 0.0;   // half the roadway, m; 0: no puddles (tunnels.hpp SEEP)

varying vec3 tW;
varying vec3 tN;
varying vec3 tC;
varying vec4 tU;
uniform vec4 tunLamps = vec4(4.0, 4.0, 1.3, 0.0);   // lamps at +-x and +-y off the middle, z over the floor; w: 1 where a pier parts two bores
const float SEEP_MIRROR = 0.34, SEEP_WALL = 1.7, SEEP_LAMP = 3.6;   // puddles: how much they mirror from right above (larger than life), how bright walls and lamps stand in them
#define TUN_EVERY 6.0
const float TUN_ASPHALT = 0.085, TUN_FLOOR = 0.24, TUN_POOL = 0.25;   // how pale the road is; the even light on what lies flat (the lamps hang low on the walls and hardly reach the middle), and how much of it comes and goes from lamp to lamp
const float TUN_STAIN = 0.3;   // how much of the stained concrete the vault takes: all of it is black blotches in lamp light
#define TUN_LAMP 1.15       // how strong they are
#define TUN_BOUNCE 0.055    // what the walls hand on
#define TUN_DAY 0.85        // the day at the mouth, and how far it reaches
#define TUN_DAY_REACH 11.0

float tuHash(vec2 p) { return tr_hash(mod(p, 509.0) + 3.0); }
float tuLine(float x, float w, float fw) { float k = max(fw, 0.0015); return (1.0 - smoothstep(w, w + k, abs(x))) * min(1.0, 2.0 * w / k + 0.15); }

void vertex() {
  mat4 world = bjs_F * MODEL_MATRIX;
  vec4 p = world * vec4(VERTEX, 1.0);
  tW = p.xyz; tN = mat3(world) * NORMAL; tC = COLOR.rgb; tU = vec4(UV, UV2);
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * p;
}

void fragment() {
  vec3 gx = dFdx(tW), gy = dFdy(tW), n = normalize(tN), v = normalize(tr_eye - tW); vec2 fu = fwidth(tU.xw) + 1e-4;
  float s = tU.x, o = tU.z, h = tU.w; vec3 c = tC, alb = tr_lin(c), nb = n; float rough = 0.8, wide = length(fu);
  bool lamp = c.r > 0.97 && c.b > 0.78, paint = c.r > 0.9 && c.b < 0.35, road = !paint && n.y > 0.9 && c.r < 0.3, wall = !lamp && abs(n.y) < 0.35 && h > 0.31 && c.r > 0.5, vault = !lamp && !wall && n.y < -0.05 && c.r > 0.35;
  float big = tr_noise(vec2(s * 0.21, h * 0.5 + o * 0.3)), fine = tr_noise(vec2(s * 2.3, h * 3.1 + o * 2.0));
  if (lamp) { ALBEDO = tr_air(tr_show(vec3(1.0, 0.93, 0.78)) * 1.6, tW); }
  else {
    if (road) { alb = vec3(TUN_ASPHALT) * (0.85 + 0.3 * big); tr_lay(M_ASPHALT_COARSE, 0.0, 0.7, 0.6, 0.0, 0.0, tW, gx, gy, n, alb, nb, rough); float lane = abs(fract(abs(o) / 3.3) - 0.5); alb *= 1.0 + 0.16 * smoothstep(0.32, 0.1, abs(lane - 0.25)) - 0.22 * smoothstep(0.1, 0.0, lane) * big; }
    else if (paint) { alb *= 0.75 + 0.2 * fine; }
    else if (wall) {   // glazed tiles, two to the metre's height five courses, each its own shade; the lowest splashed by the traffic, the joints dark
      vec2 t = vec2(s / 0.30, h / 0.15); t.x += 0.5 * mod(floor(t.y), 2.0); vec2 id = floor(t), f = fract(t) - 0.5; float near_ = 1.0 - smoothstep(0.03, 0.16, wide), k = tuHash(id);
      alb *= mix(1.0, 0.88 + 0.2 * k, near_) * (0.86 + 0.24 * big); if (k > 0.985) alb *= mix(1.0, 0.55, near_);
      float j = max(tuLine(abs(f.x) * 0.30 - 0.15, 0.003, fu.x), tuLine(abs(f.y) * 0.15 - 0.075, 0.003, fu.y)); alb = mix(alb, vec3(0.13, 0.12, 0.10), 0.7 * j * near_);
      float run = tr_noise(vec2(s * 1.7, 3.0)) * tr_noise(vec2(s * 5.0, h * 0.35)); alb *= 1.0 - 0.55 * smoothstep(0.28, 0.62, run); alb *= mix(vec3(0.42, 0.39, 0.35), vec3(1.0), smoothstep(0.2, 1.35, h + 0.5 * (big - 0.5))); rough = 0.35; }
    else if (vault) {   // cast concrete in rings, soot along the crown, lime where water has come through a joint
      tr_lay(M_CONC_STAIN, 0.0, TUN_STAIN, 0.5, 0.0, 0.0, tW, gx, gy, n, alb, nb, rough); float r = s / TUN_EVERY, d = (fract(r + 0.5) - 0.5) * TUN_EVERY, ring = floor(r + 0.5); alb *= 0.9 + 0.2 * tuHash(vec2(ring, 7.0));
      alb *= 1.0 - 0.6 * tuLine(d, 0.02, fu.x); float leak = exp(-abs(d) * 2.2) * smoothstep(0.45, 0.8, tr_noise(vec2(o * 1.3 + ring * 17.0, ring))); alb = mix(alb, vec3(0.5, 0.48, 0.43), 0.45 * leak * fine); alb = mix(alb, vec3(0.16, 0.075, 0.035), 0.5 * leak * smoothstep(0.5, 0.8, fine));
      alb *= 1.0 - 0.45 * smoothstep(-0.55, -1.0, n.y) * (0.5 + 0.7 * big); }
    else { tr_scan(6, 2.0, 0.7, 0.4, tW, gx, gy, n, alb, nb, rough); alb *= 0.8 + 0.3 * big; }
    vec2 seep = (road || paint) && n.y > 0.9 && tunHalf > 0.5 ? seep_water(tW.xz, abs(o), tunHalf, smoothstep(0.0, 3.0, tU.y)) : vec2(0.0); alb *= 1.0 - seep.y * mix(0.35, 0.5, seep.x); nb = normalize(mix(nb, n, seep.x));
    float side = o < 0.0 ? -1.0 : 1.0, mid = tunLamps.w > 0.5 ? 0.5 * (tunLamps.x + tunLamps.y) : 0.0; vec3 q = vec3(o, h, s), m = vec3(tunLamps.w > 0.5 ? (abs(o) > mid ? -side : side) : -side, 0.0, 0.0); m = normalize(vec3(m.x * sqrt(max(1.0 - n.y * n.y, 0.0)), n.y, 0.0) + vec3(0.0, 0.0, 0.0) + 0.6 * vec3(0.0, nb.y - n.y, 0.0));
    vec3 e = vec3(0.0); float at = floor(s / TUN_EVERY + 0.5);
    for (int k = -2; k <= 2; k++) for (int w = 0; w < 4; w++) {
      float a = w < 2 ? tunLamps.x : tunLamps.y, sg = (w & 1) == 0 ? 1.0 : -1.0; if (w > 1 && abs(tunLamps.y - tunLamps.x) < 0.01) break; if (a < 0.01 && (w & 1) == 1) continue; if (tunLamps.w > 0.5 && sg != side) continue;
      vec3 l = vec3(a * sg, tunLamps.z, (at + float(k)) * TUN_EVERY) - q; float d2 = dot(l, l) + 0.12, d = sqrt(d2); e += vec3(1.0, 0.86, 0.62) * (max(dot(m, l) / d, 0.0) * 0.9 + 0.1) / (1.0 + d2 * 0.42); }
    e = (e * TUN_LAMP + vec3(1.0, 0.88, 0.68) * (TUN_BOUNCE + TUN_FLOOR * smoothstep(0.8, 0.95, n.y) * (1.0 - TUN_POOL + TUN_POOL * cos(6.2832 * s / TUN_EVERY)))) * tr_unexpose + tr_open(vec3(0.0, 1.0, 0.0)) * TUN_DAY * exp(-max(tU.y, 0.0) / TUN_DAY_REACH) * (0.7 + 0.3 * n.y);
    vec3 lit = tr_stone(alb) * e; if (wall) lit += e * 0.05 * pow(1.0 - max(dot(n, v), 0.0), 3.0);   // the glaze
    if (seep.x > 0.0) {   // still water: the lamps' row, the wall and the vault over it, by hand (the grid knows no room in here)
      float ds = gx.x * gy.z - gy.x * gx.z; ds = abs(ds) < 1e-9 ? 1e-9 : ds; vec2 sx = vec2(dFdx(tU.x), dFdy(tU.x)), ox = vec2(dFdx(o), dFdy(o));
      vec2 As = vec2(sx.x * gy.z - sx.y * gx.z, sx.y * gx.x - sx.x * gy.x) / ds, Ao = vec2(ox.x * gy.z - ox.y * gx.z, ox.y * gx.x - ox.x * gy.x) / ds, wv = vec2(tr_noise(tW.xz * 5.0 + tr_time * 0.6), tr_noise(tW.zx * 5.0 - tr_time * 0.5)) - 0.5;
      vec3 r = reflect(-v, normalize(n + vec3(wv.x, 0.0, wv.y) * 0.05)); r.y = max(r.y, 0.02); vec3 d = vec3(dot(r.xz, Ao), r.y, dot(r.xz, As)); float F = SEEP_MIRROR + (1.0 - SEEP_MIRROR) * pow(1.0 - max(dot(n, v), 0.0), 3.0), wallX = tunHalf + 0.9;
      float tw = (sign(d.x) * wallX - o) / (abs(d.x) < 1e-4 ? 1e-4 : d.x), tv = (tunLamps.z + 0.6) / d.y; bool onWall = tw < tv; vec3 at_ = vec3(o, 0.0, s) + d * min(tw, tv);
      vec3 see = (onWall ? vec3(0.34, 0.32, 0.27) * mix(0.45, 1.0, smoothstep(0.2, 1.4, at_.y)) : vec3(0.16, 0.15, 0.13)) * e * (0.75 + 0.5 * tr_noise(at_.zy * vec2(0.8, 1.7))) * SEEP_WALL;
      float way = d.z * dot(sx, vec2(dFdx(tU.y), dFdy(tU.y))) < 0.0 ? 1.0 : 0.0, far = abs(d.z) * min(tw, tv); see = mix(see, tr_open(vec3(0.0, 1.0, 0.0)) * TUN_DAY * 1.3, way * smoothstep(0.75, 1.1, far / max(tU.y, 0.5)));   // the light at the nearer end
      float tl = tunLamps.z / d.y; vec3 pl = vec3(o, 0.0, s) + d * tl; float sp = 0.17 + 0.02 * tl, dz = (fract(pl.z / TUN_EVERY + 0.5) - 0.5) * TUN_EVERY, dx = min(abs(abs(pl.x) - tunLamps.x), abs(abs(pl.x) - tunLamps.y));
      see += vec3(1.0, 0.86, 0.62) * TUN_LAMP * SEEP_LAMP * tr_unexpose * exp(-(dx * dx + dz * dz * 0.12) / (sp * sp * 4.0)) / (1.0 + 0.02 * tl * tl);
      lit = mix(lit, see, F * seep.x); float bank = seep.x * (1.0 - seep.x) * 4.0; lit += e * 0.16 * bank * (0.4 + 0.6 * F); }   // the bank: a soft bright line where the water ends
    ALBEDO = tr_air(lit, tW);
  }
}
