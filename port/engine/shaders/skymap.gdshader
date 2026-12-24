// the sky as one picture round the whole horizon (longitude across, latitude down): the eye, the mirrors and the bounced light read it
shader_type canvas_item;
#include "res://shaders/port/traced-sky.gdshaderinc"
uniform sampler2D tr_sky : engine_tex, filter_linear_mipmap, repeat_enable;   // the picture that is shown now
uniform vec4 hist;   // x how much of the new one is taken; y which of the pictures this is (its steps begin elsewhere); z seconds between the two
void fragment() {
  vec2 px = vec2(FRAGCOORD.x, b_clip.z > 0.5 ? b_vp.y - FRAGCOORD.y : FRAGCOORD.y); vec3 d = sk_dir(px * b_vp.zw);
  sk_jit = fract(52.9829189 * fract(dot(floor(px), vec2(0.06711056, 0.00583715))) + hist.y * 0.61803399); vec4 c = tr_skyMap(d);
  if (hist.x < 0.999) c = mix(textureLod(tr_sky, sk_uv(sk_fromAt(d, hist.z)), 0.0), c, hist.x);
  COLOR = c;
}
