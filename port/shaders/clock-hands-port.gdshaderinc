// clock-hands-port.gdshaderinc -- src/render/clocks.ts Clocks.update, HAND-PORTED: the TS turns each hand mesh (parented to its model, at the dial's centre) once a second about the
// dial's outward axis, Quaternion.RotationAxis(axis, angle); here each hand is baked into its tile's part at its place (geo/clocks.hpp raise) with CUSTOM0 = (pivot xyz, 1 for the
// minute hand) and NORMAL = the axis, and the vertex shader does the same Rodrigues rotation in the TS frame (before bjs_F), the angles a uniform clocks_port sets every second.
// Dark hands (the TS default [0.08,0.08,0.08]), unlit, fogged like the other ported unlit materials. Used by godot/src/ground_port.h for the "clockHands" parts.

#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"

varying vec3 tW;
uniform vec2 angles = vec2(0.0);   // hour hand, minute hand: radians clockwise from twelve (handAngles)
uniform vec3 fogColour;
uniform float fogDensity;

void vertex() {
  vec3 pivot = CUSTOM0.xyz;
  float a = CUSTOM0.w > 0.5 ? angles.y : angles.x;
  vec3 n = normalize(NORMAL);
  vec3 v = VERTEX - pivot;
  vec3 p = pivot + v * cos(a) + cross(n, v) * sin(a) + n * dot(n, v) * (1.0 - cos(a));
  mat4 world = bjs_F * MODEL_MATRIX;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F;
  vec4 q = viewProjection * world * vec4(p, 1.0);
  tW = (world * vec4(p, 1.0)).xyz;
  POSITION = q;
}

void fragment() {
  vec3 fn = normalize(cross(dFdy(tW), dFdx(tW))); if (dot(fn, tr_eye - tW) < 0.0) fn = -fn; vec3 v = normalize(tr_eye - tW);
  ALBEDO = tr_air(tr_lit(tr_mat(vec3(0.012), 0.5), tW, fn, fn, v), tW);
}
