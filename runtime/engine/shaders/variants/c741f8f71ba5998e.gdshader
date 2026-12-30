#define ENGINE_SHADOW
shader_type spatial;
render_mode cull_disabled;
varying vec3 top; varying vec3 bot; varying vec3 skin;
vec3 unpack(float v) { float r = floor(v / 65536.0); float g = floor((v - r * 65536.0) / 256.0); float b = v - r * 65536.0 - g * 256.0; return vec3(r, g, b) / 255.0; }
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void vertex() { top = unpack(INSTANCE_CUSTOM.r); bot = unpack(INSTANCE_CUSTOM.g); skin = unpack(INSTANCE_CUSTOM.b); }
void fragment() {
  float rest = clamp(1.0 - COLOR.r - COLOR.g - COLOR.b, 0.0, 1.0);
  ALBEDO = lin(bot * COLOR.r + skin * COLOR.g + top * COLOR.b + vec3(0.07) * rest);
  ROUGHNESS = 0.85; }