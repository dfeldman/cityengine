#define ENGINE_WHOLE
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#define LAYER_PULL 1
#define LAYER_PULL_K 0.0400
#define LAYER_PULL_C 0.6000
#define KERB 2
#define COBBLE 1
#define SETTS 0
#define GRASS_DETAIL 1
#include "res://shaders/port/road-material.gdshaderinc"
