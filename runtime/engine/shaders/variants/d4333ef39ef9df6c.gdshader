#define ENGINE_WHOLE
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#define LAYER_PULL 1
#define LAYER_PULL_K 0.0200
#define LAYER_PULL_C 0.2000
#define PAVE 1
#define SETTS 2
#define ROAD_DETAIL 2
#define GRASS_DETAIL 2
#include "res://shaders/port/road-material.gdshaderinc"
