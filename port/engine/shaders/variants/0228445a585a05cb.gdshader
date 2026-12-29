#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;
#define SHOP_IM 1
#define FACADE_DETAIL 2
#include "res://shaders/port/facade-material.gdshaderinc"
