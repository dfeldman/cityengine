// Road variant: KERB=0 PAVE=0 TRAIL=0 GRASS_GROUND=1 CLIFF=1 (body in road-common.gdshaderinc)
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque;
#define KERB 0
#define PAVE 0
#define TRAIL 0
#define GRASS_GROUND 1
#define CLIFF 1
#include "res://shaders/road-common.gdshaderinc"
