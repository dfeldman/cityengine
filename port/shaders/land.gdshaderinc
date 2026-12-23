// land.gdshaderinc — empty ground (geo/land.hpp Ground): 8 rail ballast, rusty and oily, with weeds and bare earth; 9 a car park's worn asphalt, patched, with oil. Strengths: tune/shaders.conf
const float LD_OIL = 0.45;
const float LD_WEED = 0.55;
const float LD_PATCH = 0.42;     // share of a car park that was mended
float ld_h(vec2 p) { return fract(sin(dot(floor(p), vec2(12.9898, 78.233))) * 43758.5453); }
float ld_n(vec2 p) { vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(ld_h(p), ld_h(p + vec2(1.0, 0.0)), f.x), mix(ld_h(p + vec2(0.0, 1.0)), ld_h(p + vec2(1.0)), f.x), f.y); }
void ld_ground(int k, vec3 p, vec3 gx, vec3 gy, vec3 ng, inout vec3 alb, inout vec3 n, inout float rough) {
  float big = ld_n(p.xz / 23.0), mid = ld_n(p.xz / 5.3 + 7.0), fine_ = ld_n(p.xz / 1.1 + 3.0); rough = 0.92;
  if (k == 8) {
    float earth = smoothstep(0.52, 0.74, big * 0.6 + mid * 0.4), weed = smoothstep(0.60, 0.80, mid * 0.55 + fine_ * 0.45) * smoothstep(0.35, 0.65, big) * LD_WEED;
    alb = mix(vec3(0.150, 0.128, 0.108), vec3(0.185, 0.178, 0.168), mid) * mix(1.0, 0.62, LD_OIL * smoothstep(0.55, 0.8, 1.0 - big)); alb = mix(alb, vec3(0.170, 0.135, 0.095), earth * 0.8);
    tr_lay(earth > 0.5 ? M_SOIL : M_GRAVEL, 0.0, 0.9, 1.0, 0.0, 0.3, p, gx, gy, ng, alb, n, rough); alb = mix(alb, vec3(0.075, 0.095, 0.035) * (0.7 + 0.6 * fine_), weed);
  } else {
    vec2 c = p.xz / vec2(11.0, 7.0); float patched = step(1.0 - LD_PATCH, ld_h(c)); alb = vec3(0.105, 0.104, 0.102) * mix(0.82, 1.18, big) * mix(1.0, 0.80 + 0.3 * ld_h(c + 40.0), patched);
    alb *= 1.0 - LD_OIL * smoothstep(0.72, 0.86, fine_ * 0.5 + mid * 0.5);
    tr_lay(patched > 0.5 ? M_ASPHALT_PATCH : M_ASPHALT_CRACK, 0.0, 0.85, 0.8, 0.0, 0.6, p, gx, gy, ng, alb, n, rough);
  }
}
