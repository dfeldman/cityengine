#define ENGINE_SHADOW
shader_type spatial;
#define NIGHTCUT 0.9
render_mode cull_disabled, depth_draw_opaque;
uniform sampler2D bake : filter_nearest, repeat_disable;
uniform sampler2D tex : filter_linear_mipmap_anisotropic, repeat_enable;
uniform float frame = 0.0;        // 0..32 round the crank
uniform float clip_z = -100.0;    // rider.ts FPV_CLIP_Z
uniform float cut = 0.0;
uniform float rough = 0.8;
uniform vec3 tint = vec3(1.0);    // linear
uniform vec3 lift = vec3(0.05, 0.047, 0.044);   // the shade's floor, as the street crowd's (display space)
uniform float night = 0.0;
varying float vZ;
varying vec3 vTone;
vec3 toLin(vec3 a) { return a * (a * (a * 0.305306011 + 0.682171111) + 0.012522878); }
mat4 readVAT(float bone, float f) {
  int o = int(bone + 0.5) * 4, a = int(f); float k = f - float(a);
  mat4 A = mat4(texelFetch(bake, ivec2(o, a), 0), texelFetch(bake, ivec2(o + 1, a), 0), texelFetch(bake, ivec2(o + 2, a), 0), texelFetch(bake, ivec2(o + 3, a), 0)); a = min(a + 1, 32);
  mat4 B = mat4(texelFetch(bake, ivec2(o, a), 0), texelFetch(bake, ivec2(o + 1, a), 0), texelFetch(bake, ivec2(o + 2, a), 0), texelFetch(bake, ivec2(o + 3, a), 0));
  return A * (1.0 - k) + B * k;
}
void vertex() {
  vec4 B = CUSTOM1, W = CUSTOM2;
  mat4 M = readVAT(B.x, frame) * W.x;
  if (W.y > 0.0) M += readVAT(B.y, frame) * W.y;
  if (W.z > 0.0) M += readVAT(B.z, frame) * W.z;
  if (W.w > 0.0) M += readVAT(B.w, frame) * W.w;
  VERTEX = (M * vec4(VERTEX, 1.0)).xyz;
  NORMAL = normalize(mat3(M) * NORMAL);
  vZ = VERTEX.z; vTone = CUSTOM0.rgb;
}
void fragment() {
  if (vZ < clip_z) discard;
  vec4 t = texture(tex, vec2(UV.x, 1.0 - UV.y));
  if (t.a < cut) discard;
  vec3 lin = max(toLin(t.rgb) * tint * vTone, vec3(0.0)); lin *= min(1.0, 0.8 / max(max(lin.r, lin.g), max(lin.b, 0.001)));   // (a bright colour is dimmed whole, never clipped: a clipped red took no lift below and pale skin went blue in the shade)
  ALBEDO = lin; ROUGHNESS = rough; SPECULAR = 0.35;
  vec3 b = pow(lin, vec3(1.0 / 2.2)) + lift;
  EMISSION = max(toLin(b) - lin, vec3(0.0)) * (1.0 - NIGHTCUT * night);
}