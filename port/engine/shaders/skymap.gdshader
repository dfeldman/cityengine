// the sky as one picture round the whole horizon (longitude across, latitude down): the mirrors and the bounced light read it
shader_type canvas_item;
#include "res://shaders/port/traced-sky.gdshaderinc"
void fragment() { vec2 uv = vec2(FRAGCOORD.x, b_clip.z > 0.5 ? b_vp.y - FRAGCOORD.y : FRAGCOORD.y) * b_vp.zw; COLOR = tr_skyMap(sk_dir(uv)); }
