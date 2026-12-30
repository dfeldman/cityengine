// wet-seep.gdshaderinc — shallow puddles that never dry: the floors of tunnels and the roads under decks (road-material, tunnel-port). godot/src/splash_port.h works out the same height on the CPU, so that wheels splash where water is seen:
// change both together. Strength and share: SEEP_LOW (tests: build/live/splash/share.cpp).
const float SEEP_LOW = 0.665;      // the height of the noise at which a puddle begins: lower = more water
const float SEEP_BANK = 0.05;
const float SEEP_KERB = 0.12, SEEP_TRACK = 0.07;   // how much sooner along the kerb, in the wheels' tracks
const float SEEP_DAMP = 0.12;      // the dark damp edge round a puddle
// w: the place; ax: metres off the middle; hw: half the roadway
float seep_height(vec2 w, float ax, float hw) {
  float h = tr_noise(w * 0.23 + 17.0) * 0.55 + tr_noise(w * 0.9 + 5.0) * 0.30 + tr_noise(w * 3.7) * 0.15, l = fract(ax / 3.3), t = min(abs(l - 0.25), abs(l - 0.75)) * 3.3;
  return h + SEEP_KERB * smoothstep(1.1, 0.2, hw - ax) + SEEP_TRACK * smoothstep(0.45, 0.1, t);
}
// x: water, y: damp round it. in_: how far under the roof (0 at its edge, 1 inside)
vec2 seep_water(vec2 w, float ax, float hw, float in_) {
  if (tr_lean || in_ <= 0.0 || ax > hw + 0.05) return vec2(0.0); float h = seep_height(w, ax, hw) - 0.35 * (1.0 - in_);
  return vec2(smoothstep(SEEP_LOW, SEEP_LOW + SEEP_BANK, h), smoothstep(SEEP_LOW - SEEP_DAMP, SEEP_LOW, h));
}
// how far a road's place lies under a deck, smooth over the grid's cells
float seep_under(vec3 p) {
  if (!tr_roofed(p + vec3(0.0, 1.6, 0.0))) return 0.0; float s = 0.0; vec2 u = p.xz / 0.5 - 0.5, i = floor(u), f = u - i;
  for (int k = 0; k < 4; k++) { vec2 o = vec2(float(k & 1), float(k >> 1)); if (tr_roofed(vec3((i.x + o.x + 0.5) * 0.5, p.y + 1.6, (i.y + o.y + 0.5) * 0.5))) s += mix(1.0 - f.x, f.x, o.x) * mix(1.0 - f.y, f.y, o.y); }
  return clamp(s * 2.0 - 1.0, 0.0, 1.0);
}
