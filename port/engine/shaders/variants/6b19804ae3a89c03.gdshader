#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_never, fog_disabled;
#include "res://shaders/port/cartoon-material-static.gdshaderinc"
