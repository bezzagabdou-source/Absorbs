shader_type spatial;
render_mode unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled, blend_add;
#include "common.gdshaderinc"
uniform vec3 rel = vec3(0.0); uniform float share = 1.0; varying float vis; varying float dist;
float h1(float n) { return fract(sin(n * 91.3458) * 47453.5453); }
void vertex() { float id = float(VERTEX_ID / 4); vec3 r = vec3(h1(id + 1.7), h1(id + 37.1), h1(id + 83.9)), B = vec3(26.0, 15.0, 26.0); float fall = r.y * 4.0 + 17.0; vec3 wind = vec3(g_wind * 1.4, 0.0, g_wind * 0.8), v = vec3(wind.x, -fall, wind.z), base = CAMERA_POSITION_WORLD - B * 0.5, p = fract((r * B + v * g_time - base) / B) * B + base, dir = normalize(v - rel), to = p - CAMERA_POSITION_WORLD; dist = length(to); vec3 side = normalize(cross(dir, to / max(dist, 0.01))); float w = 0.0036 + dist * 0.00035, len = 0.5 + length(rel) * 0.016; vec3 q = p + side * VERTEX.x * w * 2.0 + dir * VERTEX.y * len; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(q, 1.0); vis = smoothstep(0.0, 1.0, g_rain) * smoothstep(g_rain, g_rain - 0.05, r.x * 0.98); }
void fragment() { ALBEDO = vec3(0.62, 0.62, 0.68) * (g_amb * 1.6 + g_lamp * vec3(0.07, 0.045, 0.028) + g_sun_col * 0.05) + 0.02; ALPHA = vis * smoothstep(1.2, 3.0, dist) * smoothstep(13.5, 9.0, dist) * smoothstep(0.0, 0.3, UV.y) * smoothstep(1.0, 0.7, UV.y) * 0.36 * (1.0 - g_under); }
