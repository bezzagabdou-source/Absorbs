shader_type spatial;
render_mode cull_disabled;
#include "common.gdshaderinc"
uniform float u_head = 0.0; uniform float u_brake = 0.0; uniform float u_rev = 0.0; uniform vec2 u_ind = vec2(0.0);
varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	ALBEDO = vec3(0.02); ROUGHNESS = 0.2; EMISSION = vec3(1.0, 0.4, 0.02) * ((lp.x > 0.0 ? u_ind.x : u_ind.y) * step(0.5, fract(g_time * 1.45)) * 6.0 + 0.05);
	FOG = air(wp, CAMERA_POSITION_WORLD); }
