#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;
#define SHOP_IM 1
#define FACADE_DETAIL 2
#define LITTER 1
#define LITTER_SITE 0
#define LITTER_WALLS 1
#include "res://shaders/port/facade-material.gdshaderinc"
