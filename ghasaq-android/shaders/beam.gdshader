shader_type spatial;
render_mode unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled, blend_add;
#include "common.gdshaderinc"
uniform float next = 0.0; varying float y;
void vertex() { y = VERTEX.y; }
void fragment() { float u = 1.0 - clamp(y / 9.0, 0.0, 1.0); ALBEDO = mix(vec3(1.0, 0.5, 0.2), vec3(0.5, 0.75, 1.0), next) * (g_night * 0.5 + 1.1); float st = smoothstep(0.86, 1.0, abs(sin(y * 2.4 - g_time * 3.5))); ALPHA = (u * u * 0.42 + st * u * 0.22) * mix(1.0, 0.4, next) * (fract(UV.x * 20.0) * 0.25 + 0.75); }
