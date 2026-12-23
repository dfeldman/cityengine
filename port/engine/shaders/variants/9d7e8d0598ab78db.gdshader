#define ENGINE_WHOLE
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#define LAYER_PULL 1
#define LAYER_PULL_K 0.0200
#define LAYER_PULL_C 0.2000
#define TRAIL 2
#define TR_RAG 0.36
#define TR_WORN 0.86
#define TR_SMOOTH 0.55
#define TR_PEBBLES 0.12
#define TR_PEBBLE 0.06
#define TR_LEAVES 0.16
#define TR_RILLS 0.35
#define TR_SHEEN 0.06
#define GRASS_DETAIL 2
#define LITTER 1
#define LITTER_SITE 3
#define LITTER_WALLS 0
#include "res://shaders/port/road-material.gdshaderinc"
