#define ENGINE_WHOLE
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#define LAYER_PULL 1
#define LAYER_PULL_K 0.0200
#define LAYER_PULL_C 0.2000
#define KERB 2
#define ASPHALT 1
#define ROAD_DETAIL 2
#define GRASS_DETAIL 1
#define LITTER 1
#define LITTER_SITE 1
#define LITTER_WALLS 0
#include "res://shaders/port/road-material.gdshaderinc"
