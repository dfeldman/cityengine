// turn-arrow.gdshader -- the ways on at the next junction: soft arrows lying on the road (engine/app/tools.cpp turnsUpdate())
// UV: metres across from the middle, metres to the tip; COLOR: tint, a = how strong (0 where the arrow begins)
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#include "./turn-arrow.gdshaderinc"
