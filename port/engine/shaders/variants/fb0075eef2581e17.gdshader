#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
uniform float night = 0.0;
varying vec3 tint; varying vec3 tW; varying vec3 tN;
const float TRAIL_SUN = 0.3, TRAIL_SKY = 0.5, TRAIL_WHITE = 0.75;
const float CRAFT_AIR = 0.12;   // of the city's haze: they fly above most of it (and the far ones are drawn nearer than they are)
void vertex() { tint = INSTANCE_CUSTOM.rgb; tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  float body = step(0.9, COLOR.a), lamp = step(0.4, COLOR.a) * (1.0 - body); vec3 c = tr_lin(mix(COLOR.rgb, tint, body)), e = tr_eye - tW, v = normalize(e), n = normalize(tN); if (dot(n, v) < 0.0) n = -n;
  float nl = max(dot(n, tr_sunDir), 0.0); vec3 col = c * (tr_open(n) * TR_FILL + tr_sun * nl);   // nothing up there shades it
  if (step(0.2, COLOR.a) * step(COLOR.a, 0.3) > 0.5) { ALBEDO = max(tr_fogOf(-v), mix(tr_fogOf(-v), tr_sun * TRAIL_SUN + tr_open(vec3(0.0, 1.0, 0.0)) * TRAIL_SKY, TRAIL_WHITE)); } else {   // ice: the light goes through it, so it has no dark side
  float F = 0.045 + 0.955 * pow(1.0 - max(dot(n, v), 0.02), 5.0); col = mix(col, tr_skyAt(reflect(-v, n), 3.0), F * 0.6) + tr_sun * pow(max(dot(n, normalize(v + tr_sunDir)), 0.0), 120.0) * 0.5;
  col = mix(col, c * tr_unexpose * 1.6, lamp * (0.3 + 0.7 * night)); ALBEDO = mix(tr_fogOf(-v), col, exp(-length(e) * tr_fogD * CRAFT_AIR)); }
}