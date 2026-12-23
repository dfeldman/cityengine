// leaf-ground.gdshaderinc: fallen leaves near the rider (geo/leaf_fall.hpp says where, godot/src/leaves_port.h fills them in), lit by traced.gdshaderinc.
// The mesh is a flat 1 x 1 grid in xz, the stem at -z; here it curls. INSTANCE_CUSTOM: x kind + hue, y curl (0.5 flat, more: a cup, less: a hump), z its own number, w rank (the high ones go first with distance)
// LEAF_SHADOW: the same leaves once more, laid flat on the ground as the dark they throw
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
uniform vec4 lfSun;    // xyz toward the sun, w how far leaves are drawn, m
varying vec4 vA;       // place on the leaf -1..1, kind, hue
varying vec4 vP;       // world, the leaf's own number
varying vec4 vN;       // normal, height over the ground
const float LF_BLADE = 0.78;   // how far a leaf bends at most, radians to its tip
void vertex() {
  float kind = floor(INSTANCE_CUSTOM.x), c = (INSTANCE_CUSTOM.y - 0.5) * 2.0, s = INSTANCE_CUSTOM.z; vec2 p = VERTEX.xz;
  mat4 w = bjs_F * MODEL_MATRIX; float d = length((VIEW_MATRIX * bjs_F * (w * vec4(0.0, 0.0, 0.0, 1.0))).xyz), R = lfSun.w;
  float keep = 1.0 - 0.6 * smoothstep(R * 0.35, R, d), k = smoothstep(-0.12, 0.02, keep - INSTANCE_CUSTOM.w) * (1.0 - smoothstep(R * 0.82, R, d)) * (1.0 + 0.35 * smoothstep(R * 0.35, R, d));
  vA = vec4(p * 2.0, kind, fract(INSTANCE_CUSTOM.x));
  float a = c * LF_BLADE * 2.0 * (0.6 + 0.8 * fract(s * 7.0)), b = c * LF_BLADE * 2.0 * (0.4 + 1.1 * fract(s * 13.0)), tw = (fract(s * 29.0) - 0.5) * 1.1 * abs(c); if (abs(a) < 0.02) a = 0.02; if (abs(b) < 0.02) b = 0.02;
  vec2 f = vec2(sin(b * p.x) / b, sin(a * p.y) / a); float y = (1.0 - cos(b * p.x)) / b + (1.0 - cos(a * p.y)) / a + tw * p.x * p.y * 2.0, low = c < 0.0 ? (1.0 - cos(b * 0.34)) / b + (1.0 - cos(a * 0.42)) / a : -0.12 * abs(tw);
  y = max(y - low, -0.02); vec3 n = normalize(vec3(-tan(clamp(b * p.x, -1.2, 1.2)) - tw * p.y * 2.0, 1.0, -tan(clamp(a * p.y, -1.2, 1.2)) - tw * p.x * 2.0));
  vec4 q = w * vec4(vec3(f.x, y, f.y) * k, 1.0); float h = y * k * length(w[1].xyz);
#ifdef LEAF_SHADOW
  q = w * vec4(f.x * k * 1.15, 0.0, f.y * k * 1.15, 1.0); q.xz -= lfSun.xz / max(lfSun.y, 0.4) * h; q.y -= 0.004;
#endif
  vP = vec4(q.xyz, s); vN = vec4(mat3(w) * n, h); POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * vec4(q.xyz, 1.0);
}
// inside the leaf: above 0, about 1 in the middle; vein: 1 on a rib
float lf_shape(vec2 p, float kind, float s, out float vein) {
  float z = p.y, x = abs(p.x), e;
  if (kind < 0.5) {   // plane, maple: five lobes, coarse teeth
    vec2 q = p - vec2(0.0, -0.42); float r = length(q), t = atan(q.x, q.y), l = abs(cos(t * 3.4)), R = mix(0.50, 1.36, pow(l, 1.3)) * (1.0 - 0.20 * abs(t)) * (0.95 + 0.07 * cos(t * 31.0 + s * 9.0)); if (abs(t) > 2.35) R *= 0.45;
    e = 1.0 - r / max(R, 0.05); vein = (1.0 - smoothstep(0.0, 0.035, abs(sin(t * 3.4)) * r * 0.3)) * step(abs(t), 2.1);
  } else {
    float m = 1.0 - z * z, w = kind < 1.5 ? 0.66 * sqrt(max(m, 0.0)) * (1.0 - 0.30 * z) * (0.98 + 0.04 * cos(z * 60.0)) : kind < 2.5 ? 0.56 * sqrt(max(m, 0.0)) * (1.0 + 0.25 * z) * (0.80 + 0.20 * cos(z * 13.0 + 0.6)) : kind < 3.5 ? 0.17 * max(m, 0.0) : 0.40 * pow(max(m, 0.0), 0.75);
    if (z < -0.86) w = 0.0; e = w > 0.0 ? 1.0 - x / w : -1.0; vein = max(1.0 - smoothstep(0.0, 0.03, x), 0.7 * (1.0 - smoothstep(0.0, 0.16, abs(fract((z - x * 0.8) * 4.5) - 0.5))) * step(kind, 2.5));
  }
  if (x < 0.028 && z < -0.35) e = max(e, 0.5); return e;   // the stem
}
void fragment() {
  float vein, e = lf_shape(vA.xy, floor(vA.z + 0.5), vP.w, vein);
#ifdef LEAF_SHADOW
  float dark = smoothstep(-0.25, 0.25, e); if (dark < 0.01) discard; vec3 u = vec3(0.0, 1.0, 0.0); float sun = tr_sunDir.y > 0.05 ? tr_sunSeen(vP.xyz, u, false) : 0.0;
  ALBEDO = mix(vec3(1.0), mix(vec3(0.62), vec3(0.36, 0.38, 0.43), sun), dark * smoothstep(0.0, 0.012, vN.w + 0.006)); ALPHA = 1.0;
#else
  if (e < 0.0) discard;
  vec3 ng = normalize(vN.xyz), v = normalize(tr_eye - vP.xyz); bool back = dot(ng, v) < 0.0; if (back) ng = -ng;
  float kind = floor(vA.z + 0.5), h = vA.w, s = vP.w, g = tr_noise(vA.xy * 3.0 + s * 71.0), g2 = tr_noise(vA.xy * 11.0 + s * 37.0); vec3 a, b, c;   // three colours of a kind: fresh fallen, dry, old
  if (kind < 0.5) { a = vec3(0.76, 0.58, 0.22); b = vec3(0.62, 0.43, 0.23); c = vec3(0.40, 0.27, 0.17); }
  else if (kind < 1.5) { a = vec3(0.84, 0.68, 0.20); b = vec3(0.70, 0.46, 0.18); c = vec3(0.42, 0.28, 0.16); }
  else if (kind < 2.5) { a = vec3(0.66, 0.42, 0.20); b = vec3(0.52, 0.33, 0.19); c = vec3(0.34, 0.23, 0.15); }
  else if (kind < 3.5) { a = vec3(0.56, 0.55, 0.32); b = vec3(0.62, 0.36, 0.24); c = vec3(0.60, 0.50, 0.37); }
  else { a = vec3(0.36, 0.40, 0.17); b = vec3(0.68, 0.50, 0.20); c = vec3(0.42, 0.26, 0.17); }
  vec3 col = tr_lin(h < 0.4 ? mix(a, b, h * 1.5) : h < 0.75 ? mix(b, c, (h - 0.4) * 1.6) : mix(c, b, (h - 0.75) * 1.4));
  col *= 0.82 + 0.36 * g; col = mix(col, tr_lin(c) * 0.55, smoothstep(0.62, 0.80, g2) * 0.7 + (1.0 - smoothstep(0.0, 0.16, e)) * 0.35); col = mix(col, col * 1.35 + 0.012, vein * 0.55); if (back) col = mix(col, vec3(dot(col, vec3(0.333))) * 1.15, 0.30);
  TrMat m = tr_mat(col, back ? 0.8 : 0.52); m.ao = mix(0.62, 1.0, smoothstep(0.0, 0.03, vN.w)); vec3 rad = tr_lit(m, vP.xyz, ng, ng, v);
  float thru = max(-dot(ng, tr_sunDir), 0.0); if (thru > 0.02 && dot(tr_sun, vec3(1.0)) > 0.003) rad += col * vec3(1.15, 0.9, 0.45) * tr_sun * thru * 0.42 * tr_sunSeen(vP.xyz, -ng, false);
  ALBEDO = tr_air(rad, vP.xyz);
#endif
}
