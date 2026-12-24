#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
uniform sampler2D plume : filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec3 headRest = vec3(0.0);
varying vec3 tW; varying vec3 tN; varying vec2 vUv; varying vec2 vI;
const vec3 GREEN = vec3(0.020, 0.170, 0.085), PURPLE = vec3(0.060, 0.050, 0.170);
vec3 turnHead(vec3 p, float pitch, float yaw) { float c = cos(pitch), s = sin(pitch); p.yz = vec2(p.y * c - p.z * s, p.y * s + p.z * c); c = cos(yaw); s = sin(yaw); p.xz = vec2(p.x * c + p.z * s, -p.x * s + p.z * c); return p; }
void vertex() {
  float q = floor(INSTANCE_CUSTOM.x), legs = floor(q / 256.0), open = floor(mod(q, 256.0) / 128.0), flap = mod(q, 128.0) / 63.5 - 1.0, w = COLOR.r;
  float pw = floor(INSTANCE_CUSTOM.w), pitch = pw / 128.0 - 2.0, yaw = (INSTANCE_CUSTOM.w - pw) * 6.4 - 3.2; vec3 v = VERTEX, n = NORMAL;
  if (COLOR.g > 0.75) { if (open < 0.5) v = vec3(0.0); else { float a = flap * 0.9 + 0.15, x = abs(v.x); v.y += x * sin(a); v.x *= cos(a); } }
  else if (COLOR.g > 0.25) { if (legs < 0.5) v = vec3(0.0); else v.z += (VERTEX.x > 0.0 ? 1.0 : -1.0) * flap * max(0.0, -v.y) * 0.35; }
  v = mix(v, turnHead(v - headRest, pitch, yaw) + headRest + vec3(0.0, INSTANCE_CUSTOM.y, INSTANCE_CUSTOM.z), w); n = mix(n, turnHead(n, pitch, yaw), w);
  VERTEX = v; NORMAL = n; vUv = UV; vI = vec2((INSTANCE_CUSTOM.x - q) * 2.0, COLOR.b);
  tW = (MODEL_MATRIX * vec4(v, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(n, 0.0)).xyz * vec3(1.0, 1.0, -1.0);
}
void fragment() {
  vec3 v = normalize(tr_eye - tW), n = normalize(tN + vec3(0.0, 0.0001, 0.0)); if (dot(n, v) < 0.0) n = -n; vec4 t = texture(plume, vUv); vec3 c = tr_lin(t.rgb) * vI.x; float nv = max(dot(n, v), 0.0);
  c = mix(c, mix(PURPLE, GREEN, clamp(nv * 1.6, 0.0, 1.0)), t.a * 0.6);
  TrMat m = tr_mat(c, mix(0.7, 0.4, t.a)); m.ao = mix(0.5, 1.0, vI.y); m.f0 = mix(0.03, 0.08, t.a);
  ALBEDO = tr_air(tr_lit(m, tW, n, n, v), tW);
}