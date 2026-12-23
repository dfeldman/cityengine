#define ENGINE_SHADOW
shader_type spatial;
render_mode cull_disabled;
uniform float night = 0.0;
varying vec3 tint; varying float vKind; varying vec3 vP;
const float PANE_GLOW = 0.55, PANE_LONG = 1.35, PANE_ROUGH = 0.12;   // the saloon's light in the windows after dark; a window between two posts, m
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void vertex() { tint = INSTANCE_CUSTOM.rgb; vKind = COLOR.a; vP = VERTEX; }
void fragment() {
  float body = step(0.9, vKind), pane = step(0.045, COLOR.b - COLOR.r) * step(COLOR.b, 0.28) * step(vKind, 0.39);   // the builders' glass: dark and a little blue
  float lamp = step(0.4, vKind) * (1.0 - body);
  ALBEDO = lin(mix(COLOR.rgb, tint, body));
  float post = smoothstep(0.03, 0.05, abs(fract(vP.z / PANE_LONG) - 0.5) * -1.0 + 0.5);
  EMISSION = lin(COLOR.rgb) * lamp * (0.35 + 0.65 * night) + vec3(1.0, 0.8, 0.55) * PANE_GLOW * pane * post * night;
  ROUGHNESS = mix(0.5, PANE_ROUGH, pane); METALLIC = 0.15 * (1.0 - pane);
}