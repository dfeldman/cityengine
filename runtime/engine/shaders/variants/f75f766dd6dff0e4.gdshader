#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#define COBBLE 1
#define ST_KIND 6
#define SETTS 0
#define GRASS_DETAIL 1
#define LITTER 1
#define LITTER_SITE 2
#define LITTER_WALLS 0
#include "res://shaders/port/road-material.gdshaderinc"
