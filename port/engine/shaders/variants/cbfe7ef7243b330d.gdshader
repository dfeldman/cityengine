// leaf-ground-shadow.gdshader: the small dark under and beside each fallen leaf.
shader_type spatial;
render_mode unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled;
#define LEAF_SHADOW 1
#include "./leaf-ground.gdshaderinc"
