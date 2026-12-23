#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define GRASS_DETAIL 2
#define GRASS_GROUND 1
#define COURTS 2
#define LITTER 1
#define LITTER_SITE 4
#define LITTER_WALLS 0
#include "res://shaders/port/road-material.gdshaderinc"
