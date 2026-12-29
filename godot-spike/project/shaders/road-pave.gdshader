// Road variant: KERB=0 PAVE=2 TRAIL=0 GRASS_GROUND=0 CLIFF=0 (body in road-common.gdshaderinc)
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque;
#define KERB 0
#define PAVE 2
#define TRAIL 0
#define GRASS_GROUND 0
#define CLIFF 0
#include "res://shaders/road-common.gdshaderinc"
