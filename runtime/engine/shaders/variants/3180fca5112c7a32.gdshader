#define ENGINE_WHOLE
#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;
#define PHONE_ROOM 1
#include "res://shaders/port/facade-material.gdshaderinc"
