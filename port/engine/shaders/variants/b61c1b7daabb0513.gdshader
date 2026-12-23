#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
uniform sampler2D plume : filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec3 headRest = vec3(0.0);
uniform float pigeon = 0.0;
varying vec3 tW; varying vec3 tN; varying vec3 vB; varying vec2 vUv; varying vec4 vI;
const vec3 GREEN = vec3(0.030, 0.150, 0.090), PURPLE = vec3(0.150, 0.050, 0.150);
vec3 turnHead(vec3 p, float pitch, float yaw) { float c = cos(pitch), s = sin(pitch); p.yz = vec2(p.y * c - p.z * s, p.y * s + p.z * c); c = cos(yaw); s = sin(yaw); p.xz = vec2(p.x * c + p.z * s, -p.x * s + p.z * c); return p; }
void vertex() {
  float q = floor(INSTANCE_CUSTOM.x), open = floor(q / 16384.0), puff = floor(mod(q, 16384.0) / 256.0) / 63.0, lum = mod(q, 256.0) / 128.0, pw = floor(INSTANCE_CUSTOM.w), w = COLOR.r;
  float pitch = pw / 128.0 - 2.0, yaw = (INSTANCE_CUSTOM.w - pw) * 4.0 - 2.0; vec3 v = VERTEX, n = NORMAL; vB = VERTEX;
  if (open > 0.5 && COLOR.g > 0.5) v = vec3(0.0);
  v.x *= 1.0 + 0.16 * puff * (1.0 - w); v.y *= 1.0 + 0.10 * puff * (1.0 - w);
  v = mix(v, turnHead(v - headRest, pitch, yaw) + headRest + vec3(0.0, INSTANCE_CUSTOM.y, INSTANCE_CUSTOM.z), w); n = mix(n, turnHead(n, pitch, yaw), w);
  VERTEX = v; NORMAL = n; vUv = UV; vI = vec4(lum, INSTANCE_CUSTOM.x - q, COLOR.b, w);
  tW = (MODEL_MATRIX * vec4(v, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(n, 0.0)).xyz * vec3(1.0, 1.0, -1.0);
}
void fragment() {
  vec3 v = normalize(tr_eye - tW), n = normalize(tN); if (dot(n, v) < 0.0) n = -n; vec4 t = texture(plume, vUv); vec3 c = tr_lin(t.rgb) * vI.x; float sh = t.a;
  if (pigeon > 0.5 && vUv.y < 0.8 || pigeon > 0.5 && vUv.x < 0.5) {
    if (vI.y > 0.80) { vec3 b = vec3(abs(vB.x), vB.yz) * 24.0 + vI.y * 91.0; float m = tr_noise(b.yz) * 0.6 + tr_noise(b.xz * 1.9) * 0.4, k = smoothstep(0.50, 0.56, m + (vI.y - 0.9) * 1.2); c = mix(c, vec3(0.74, 0.73, 0.70) * (0.7 + 0.6 * dot(c, vec3(0.33))), k); sh *= 1.0 - k; }   // splashed with white
    else if (vI.y > 0.72) { float g = dot(c, vec3(0.3, 0.6, 0.1)); c = mix(c, vec3(1.45, 0.78, 0.52) * (g * 0.8 + 0.03), 0.8); }   // the red ones
  }
  float nv = max(dot(n, v), 0.0), hue = clamp((nv - 0.35) * 2.0 + 0.15 * n.y + (tr_noise(vB.yz * 60.0) - 0.5) * 0.5, 0.0, 1.0);
  c = mix(c, mix(PURPLE, GREEN, hue) * (0.75 + 0.5 * vI.x), sh * 0.62);
  TrMat m = tr_mat(c, mix(0.72, 0.42, sh)); m.ao = mix(0.45, 1.0, vI.z); m.f0 = mix(0.03, 0.09, sh); if (vUv.x > 0.79 && vUv.y > 0.81) { m.rough = 0.25; m.f0 = 0.05; }
  ALBEDO = tr_air(tr_lit(m, tW, n, n, v), tW);
}