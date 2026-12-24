#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, depth_draw_opaque, cull_disabled;
#define FOLIAGE_GAIN 1.6
#define LEAF_LONG 0.085
#define LEAF_FROM 15.0
#define LEAF_TO 24.0
#define LEAF_THROUGH 0.70
#define LEAF_ROUND 0.55
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform bool has_tex = false;
uniform vec3 col = vec3(1.0);
uniform float metallic = 0.0;
uniform vec3 hemi_sky; uniform vec3 hemi_ground; uniform vec3 sun_col; uniform vec3 sun_to;
uniform int bark = -1;
uniform float leaf_cut = 0.0;
#define TRACED_DONE 1
varying vec3 tW; varying vec3 tN; varying vec3 tO;
vec4 lf_h(vec3 p) { vec4 q = fract(p.xyzx * vec4(0.1031, 0.1030, 0.0973, 0.1099)); q += dot(q, q.wzxy + 33.33); return fract((q.xxyz + q.yzzw) * q.zywx); }
void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); vec3 o_ = (MODEL_MATRIX * vec4(VERTEX.x, 0.0, VERTEX.z, 0.0)).xyz * vec3(1.0, 1.0, -1.0); tO = vec3(o_.x, 0.6 + 0.5 * length(o_.xz), o_.z); }
void fragment() {
  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);
  if (tr_him.w > 0.5) { vec3 d_ = tW - tr_eye, a_ = tr_him.xyz - tr_eye; float A_ = max(length(a_), 0.1); a_ /= A_; float s_ = dot(d_, a_), r_ = length(d_ - a_ * s_);
    float k_ = max(1.0 - smoothstep(1.3, 2.8, length(d_)), (1.0 - smoothstep(1.0, 1.9, r_)) * step(s_, A_ + 0.3)); if (tr_hash(floor(FRAGCOORD.xy)) < k_) discard; }
  vec3 n = normalize(tN), v = normalize(tr_eye - tW), base = t.rgb * col * COLOR.rgb * (1.0 - metallic) * FOLIAGE_GAIN;
  float leafK = 0.0; if (leaf_cut > 0.0) { n = normalize(mix(n, normalize(tO), LEAF_ROUND)); }
  if (leaf_cut > 0.75) { vec3 ax = dFdx(tW), ay = dFdy(tW); vec2 ux = dFdx(UV), uy = dFdy(UV); leafK = 1.0 - smoothstep(LEAF_FROM, LEAF_TO, distance(tr_eye, tW));
    if (leafK > 0.0) { float mpu = sqrt(length(cross(ax, ay)) / max(abs(ux.x * uy.y - ux.y * uy.x), 1e-12)), N = exp2(clamp(floor(log2(mpu / LEAF_LONG) + 0.5), 0.0, 7.0)); bool hit = false; vec4 r = vec4(0.5); float rib = 1.0;
      for (int i = 0; i < 5; i++) { float fi = float(i), c0 = cos(fi * 1.9 + 0.3), s0 = sin(fi * 1.9 + 0.3); vec2 g = vec2(c0 * UV.x - s0 * UV.y, s0 * UV.x + c0 * UV.y) * N * (1.0 + 0.13 * fi) + fi * 7.31, id = floor(g); vec4 h = lf_h(vec3(id + 50.0, fi + 2.0));
        float an = h.x * 6.2832; vec2 q = g - id - 0.5 - (h.yz - 0.5) * 0.12; q = vec2(cos(an) * q.x + sin(an) * q.y, -sin(an) * q.x + cos(an) * q.y); float al = q.x / 0.47, wd = 0.25 * (1.0 - al * al) * (1.0 - 0.35 * al); if (abs(al) < 1.0 && abs(q.y) < wd) { hit = true; r = h; rib = abs(q.y) / max(wd, 0.001); break; } }
      if (!hit && leafK > lf_h(vec3(floor(FRAGCOORD.xy), 1.0)).x) discard;
      base *= mix(vec3(1.0), vec3(0.80 + 0.55 * r.w, 0.85 + 0.42 * r.w, 0.75 + 0.35 * r.y) * (0.92 + 0.16 * smoothstep(0.25, 0.05, rib)), leafK); n = normalize(n + (r.wyz - 0.5) * 0.9 * leafK); } }
  float nl = dot(n, tr_sunDir), nv = max(dot(n, v), 0.0); vec3 sun = tr_sun * tr_sunSeen(tW, tr_sunDir, true), through = base * vec3(1.15, 1.3, 0.55);
  vec3 amb = tr_ambient(tW, normalize(n + vec3(0.0, 0.35, 0.0))) + tr_lamps(tW, n);
  ALBEDO = tr_air(base * (sun * (0.18 + 0.62 * max(nl, 0.0)) + amb) + through * (sun * (leaf_cut > 0.0 ? LEAF_THROUGH : 0.42) + amb * (leaf_cut > 0.0 ? 0.22 : 0.0)) * max(-nl * 0.5 + 0.5, 0.0) * (0.4 + 0.6 * max(dot(-v, tr_sunDir), 0.0)) + sun * 0.02 * pow(1.0 - nv, 3.0), tW);
  ALPHA = t.a;
  ALPHA_SCISSOR_THRESHOLD = 0.450000;
}
