// clock-hands-port.gdshaderinc -- src/render/clocks.ts Clocks.update, HAND-PORTED: the TS turns each hand mesh (parented to its model, at the dial's centre) once a second about the
// dial's outward axis, Quaternion.RotationAxis(axis, angle); here each hand is baked into its tile's part at its place (geo/clocks.hpp raise) with CUSTOM0 = (pivot xyz, 1 for the
// minute hand) and NORMAL = the axis, and the vertex shader does the same Rodrigues rotation in the TS frame (before bjs_F), the angles a uniform clocks_port sets every second.
// Dark hands (the TS default [0.08,0.08,0.08]), unlit, fogged like the other ported unlit materials. Used by godot/src/ground_port.h for the "clockHands" parts.

#include "./bjs-common.gdshaderinc"

varying float vDepth;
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
  vDepth = q.w;
  POSITION = q;
}

void fragment() {
  float fog = 1.0 - exp(-vDepth * fogDensity);
  ALBEDO = bjs_lin(mix(vec3(0.08), fogColour, clamp(fog, 0.0, 1.0)));
}
