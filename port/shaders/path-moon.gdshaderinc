// path-moon.gdshaderinc — geo/night_lights.hpp moon(): the ground along park paths a little paler at night, as eyes used to the dark see it. Multiplies what is drawn: the path keeps its look. CUSTOM0 red = how much.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float PM_GAIN = 2.0;                    // times the ground's light on the path
const vec3 PM_TINT = vec3(0.90, 0.98, 1.10);
const vec2 PM_FAR = vec2(50.0, 90.0);         // m: it goes
const float PM_PULL = 0.015;                   // towards the eye, of the distance: over the bumps of the drawn ground
varying float vK;
uniform float night;
void vertex() {
  vec4 c = BJS_COLOR; mat4 view = VIEW_MATRIX * bjs_F; vec4 e = view * (bjs_F * MODEL_MATRIX * vec4(VERTEX, 1.0));
  vK = c.r * (1.0 - smoothstep(PM_FAR.x, PM_FAR.y, length(e.xyz))) * night; POSITION = PROJECTION_MATRIX * vec4(e.xyz * (1.0 - PM_PULL), 1.0);
}
void fragment() { ALBEDO = mix(vec3(1.0), PM_TINT * PM_GAIN, clamp(vK, 0.0, 1.0)); ALPHA = 1.0; }
