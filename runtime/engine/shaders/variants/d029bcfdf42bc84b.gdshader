#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
uniform float night = 0.0;
uniform vec3 sunG = vec3(0.4, 0.8, 0.4);
varying vec3 tint; varying float vKind; varying float shade;
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void vertex() {
  tint = INSTANCE_CUSTOM.rgb; vKind = COLOR.a;
  vec3 n = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
  float sun = dot(n, normalize(sunG)) * 0.5 + 0.5;
  shade = mix(1.0, 0.28, night) * (0.58 + 0.42 * sun);
}
void fragment() {
  float body = step(0.9, vKind);
  float lamp = step(0.4, vKind) * (1.0 - body);
  vec3 c = lin(mix(COLOR.rgb, tint, body));
  ALBEDO = mix(c * shade, c * 1.6, lamp * (0.3 + 0.7 * night));
}