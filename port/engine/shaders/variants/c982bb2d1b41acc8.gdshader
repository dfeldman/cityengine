shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define LAYER_PULL 1
#define LAYER_PULL_K 0.0400
#define LAYER_PULL_C 0.6000
#define SETTS 0
#include "res://shaders/port/road-paint.gdshaderinc"
