shader_type spatial;
render_mode unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled;
#include "common.gdshaderinc"
varying float a;
void vertex() { a = mix(INSTANCE_CUSTOM.x, INSTANCE_CUSTOM.y, VERTEX.z + 0.5); POSITION = PROJECTION_MATRIX * MODELVIEW_MATRIX * vec4(VERTEX, 1.0); POSITION.z += 0.00003 * POSITION.w; }
void fragment() { ALBEDO = vec3(0.006); ALPHA = a * 0.72 * (1.0 - g_wet * 0.65); }
