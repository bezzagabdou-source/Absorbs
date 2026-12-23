shader_type spatial;
render_mode unshaded, blend_add, depth_draw_never, cull_disabled, fog_disabled;
#include "common.gdshaderinc"
uniform sampler2D t_map : source_color, filter_linear_mipmap;
void fragment() { ALBEDO = texture(t_map, UV).rgb * (g_night * 1.6 + 1.1) * (g_lamp * 0.35 + 0.75); }
