// boat-glass.gdshader: what one looks through on the port's own boats: the trip boats' vaults, the wheelhouses, the ferry's saloons (boat_fleet.hpp Boat::glass). People and seats behind are real.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./see-through.gdshaderinc"
const float GLASS_F0 = 0.075;
const float GLASS_DIM = 0.13;   // what it keeps of the light behind it
varying vec3 vP; varying vec3 vN;
void vertex() { mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q; }
void fragment() {   // see-through.gdshaderinc: the one clear glass of the port
  vec3 ng = normalize(vN), v = normalize(tr_eye - vP); if (dot(ng, v) < 0.0) ng = -ng; vec4 c = st_pane(vP, ng, v, GLASS_F0, GLASS_DIM, vec3(0.10), 0.1, 0.0); ALBEDO = c.rgb; ALPHA = c.a;
}
