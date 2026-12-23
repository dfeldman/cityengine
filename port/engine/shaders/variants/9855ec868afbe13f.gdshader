#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled;
uniform float night = 0.0;
uniform vec3 sunG = vec3(0.4, 0.8, 0.4);
varying vec3 tint; varying float shade;
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void vertex() {
  tint = INSTANCE_CUSTOM.rgb;
  vec3 n = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
  float sun = dot(n, normalize(sunG)) * 0.5 + 0.5;
  shade = mix(1.0, 0.28, night) * (0.5 + 0.5 * sun);
}
void fragment() {
  ALBEDO = lin(COLOR.rgb * tint) * shade;
}