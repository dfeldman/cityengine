#define ENGINE_WHOLE
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#define LAYER_PULL 1
#define LAYER_PULL_K 0.0200
#define LAYER_PULL_C 0.2000
#define TRAIL 3
#define TR_RAG 0.26
#define TR_WORN 1.08
#define TR_SMOOTH 0.45
#define TR_PEBBLES 0.5
#define TR_PEBBLE 0.045
#define TR_LEAVES 0.08
#define TR_RILLS 0.15
#define TR_SHEEN 0.05
#define GRASS_DETAIL 1
#define LITTER 1
#define LITTER_SITE 3
#define LITTER_WALLS 0
#include "res://shaders/port/road-material.gdshaderinc"
