shader_type spatial;
render_mode unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled;
stencil_mode read, compare_not_equal, 2;
#include "res://shaders/port/shadows-blob.gdshaderinc"
