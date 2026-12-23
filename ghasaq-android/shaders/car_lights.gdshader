shader_type spatial;
render_mode cull_disabled;
#include "common.gdshaderinc"
uniform sampler2D t_map : source_color, filter_linear_mipmap; uniform float u_head = 0.0; uniform float u_brake = 0.0; uniform float u_rev = 0.0; uniform vec2 u_ind = vec2(0.0);
varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	vec3 c = texture(t_map, UV).rgb; float front = step(0.0, lp.z), rear = 1.0 - front, red = clamp((c.r - max(c.g, c.b)) * 4.0, 0.0, 1.0), orange = clamp((c.r - c.b) * 3.0, 0.0, 1.0) * step(c.r * 0.3, c.g) * step(c.b * 1.6, c.g), white = smoothstep(0.25, 0.75, c.g) * (1.0 - red), ind = (lp.x > 0.0 ? u_ind.x : u_ind.y) * step(0.5, fract(g_time * 1.45)); ALBEDO = c * 0.7; ROUGHNESS = 0.08; METALLIC = 0.1; EMISSION = vec3(1.0, 0.93, 0.8) * white * front * u_head * 7.0 + vec3(1.0, 0.02, 0.015) * (red + c.r * 0.15) * rear * (u_brake * 9.0 + u_head * 1.3) + vec3(0.9, 0.95, 1.0) * white * rear * u_rev * 5.0 + vec3(1.0, 0.36, 0.02) * orange * ind * 7.0 + c * city_light(wp, n, 0.5);
	FOG = air(wp, CAMERA_POSITION_WORLD); }
