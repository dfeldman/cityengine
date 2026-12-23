#define ENGINE_SHADOW
shader_type spatial;
render_mode cull_disabled;
uniform float night = 0.0;
varying vec3 tint; varying float vKind;
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void vertex() { tint = INSTANCE_CUSTOM.rgb; vKind = COLOR.a; }
void fragment() {
  float body = step(0.9, vKind);
  float lamp = step(0.4, vKind) * (1.0 - body);
  ALBEDO = lin(mix(COLOR.rgb, tint, body));
  EMISSION = lin(COLOR.rgb) * lamp * (0.35 + 0.65 * night);
  ROUGHNESS = 0.5; METALLIC = 0.15;
}