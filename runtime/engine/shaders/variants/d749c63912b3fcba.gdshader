#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#define LAYER_PULL 1
#define LAYER_PULL_K 0.0200
#define LAYER_PULL_C 0.2000
#define TRAIL 4
#define TR_RAG 0.1
#define TR_WORN 0.93
#define TR_SMOOTH 0.5
#define TR_PEBBLES 0.28
#define TR_PEBBLE 0.035
#define TR_LEAVES 0.06
#define TR_RILLS 0.4
#define TR_SHEEN 0.1
#define GRASS_DETAIL 2
#define LITTER 1
#define LITTER_SITE 3
#define LITTER_WALLS 0
#include "res://shaders/port/road-material.gdshaderinc"
