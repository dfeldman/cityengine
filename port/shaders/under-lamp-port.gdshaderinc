// under-lamp-port.gdshaderinc -- the lamps that hang under decks (geo/underpass.hpp): warm glass that burns by day too, and its iron cap.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
varying vec3 tW;
varying vec3 tN;
varying vec3 tC;
void vertex() { mat4 world = bjs_F * MODEL_MATRIX; vec4 p = world * vec4(VERTEX, 1.0); tW = p.xyz; tN = mat3(world) * NORMAL; tC = COLOR.rgb; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * p; }
void fragment() { vec3 n = normalize(tN), v = normalize(tr_eye - tW); if (tC.r > 0.5) ALBEDO = tr_air(tr_show(vec3(1.0, 0.90, 0.70)) * (1.5 + 0.9 * max(dot(n, v), 0.0)), tW); else ALBEDO = tr_air(tr_lit(tr_mat(tr_lin(tC), 0.5), tW, n, n, v), tW); }
