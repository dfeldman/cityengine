// triangles over the frame in pixels (render.hpp draw2D): the map, the development overlay. The picture's red is coverage for text; white for plain fills.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, depth_test_disabled, fog_disabled;
#define TRACED_DONE 1   // screen colours as they are: without this the baker takes it for a street material and scales them by the exposure, and the whole interface was black
uniform sampler2D pic : filter_linear, repeat_disable;
uniform vec4 view = vec4(1.0, 1.0, 0.0, 0.0);   // 2 / width, 2 / height
void vertex() { POSITION = vec4(VERTEX.x * view.x - 1.0, 1.0 - VERTEX.y * view.y, 0.5, 1.0); }
void fragment() { vec4 t = texture(pic, UV); ALBEDO = COLOR.rgb * t.rgb; ALPHA = COLOR.a * t.a; }
