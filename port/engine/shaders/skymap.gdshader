// the sky as one picture round the whole horizon (longitude across, latitude down): the mirrors and the bounced light read it
shader_type canvas_item;
#include "res://shaders/port/traced-sky.gdshaderinc"
void fragment() { vec2 uv = vec2(FRAGCOORD.x, b_clip.z > 0.5 ? b_vp.y - FRAGCOORD.y : FRAGCOORD.y) * b_vp.zw; float a = uv.x * 6.2831853, th = uv.y * 3.14159265; COLOR = vec4(tr_skyFn(vec3(sin(th) * sin(a), cos(th), sin(th) * cos(a))), 1.0); }
