// food.gdshader: the order in the basket of the player's bicycle (godot/src/food_port.h): its painted picture in the traced light, as the bicycle round it (city-bike.gdshaderinc).
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
uniform sampler2D pic : source_color, filter_linear_mipmap, repeat_disable;
uniform float front = 0.0;     // first person: 1, drawn before whatever stands in the bars, as the bicycle
uniform float rim = 0.186;     // metres from its foot to the basket's rim: below it, less of the sky
const float MOST = 0.60;       // no picture is lighter than this: icing and paper stay below the glare of the lamps
varying vec4 vC; varying vec3 vP; varying vec3 vN;
void vertex() {
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL; vC = vec4(UV, VERTEX.y, 0.0);
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
#ifndef ENGINE_SHADOW
  if (front > 0.5) POSITION.z = 0.5 * (POSITION.z + POSITION.w);
#endif
}
void fragment() {
  vec3 ng = normalize(vN), v = normalize(tr_eye - vP); if (dot(ng, v) < 0.0) ng = -ng;
  TrMat m = tr_mat(min(texture(pic, vC.xy).rgb, vec3(MOST)), 0.62); m.coat = 0.10;
  m.ao = mix(0.50, 1.0, smoothstep(0.0, rim, vC.z)) * mix(0.75, 1.0, smoothstep(-0.7, 0.3, ng.y));
  ALBEDO = tr_air(tr_lit(m, vP + (ng + tr_sunDir) * 0.012 * front, ng, ng, v), vP);
}
