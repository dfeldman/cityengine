#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float SS_GLOW = 0.55;     // a lit line after dark: its ink at this much of full
const float SS_FAT = 0.17;      // the strokes are this much fatter from afar
uniform sampler2D page : filter_linear_mipmap, repeat_disable;
varying vec3 tW; varying vec4 vC;
void vertex() { vec4 w = (bjs_F * MODEL_MATRIX) * vec4(VERTEX, 1.0); tW = w.xyz; vC = CUSTOM0; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * w; }
void fragment() {
  float px = max(length(dFdx(UV) * vec2(textureSize(page, 0))), length(dFdy(UV) * vec2(textureSize(page, 0))));   // page points a pixel
  float d = texture(page, UV, -0.8).r - 0.5 + SS_FAT * smoothstep(1.0, 5.0, px); if (d < 0.0) discard;   // (a dense character's thin strokes sank below the middle in the small pictures of the page: whole parts were missing)
  vec3 v = normalize(tr_eye - tW), n = normalize(cross(dFdy(tW), dFdx(tW))); if (dot(n, v) < 0.0) n = -n;
  vec3 lit = tr_lit(tr_mat(tr_lin(vC.rgb) * 0.85, 0.45), tW, n, n, v) + tr_show(vC.rgb) * SS_GLOW * step(0.5, vC.a) * clamp(tr_night, 0.0, 1.0);
  ALBEDO = tr_air(lit, tW);
}
