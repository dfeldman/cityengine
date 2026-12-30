#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define GRASS_DETAIL 1
#define LITTER_SITE 2
#include "res://shaders/port/facade-material.gdshaderinc"
