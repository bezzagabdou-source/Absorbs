shader_type spatial;
render_mode cull_disabled, depth_draw_never;
#include "common.gdshaderinc"

varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	float F = pow(1.0 - clamp(abs(dot(n, V)), 0.0, 1.0), 3.0); vec3 bd = beads(lp, ln, 20.0) * g_wet; ALBEDO = vec3(0.012, 0.016, 0.018); ROUGHNESS = 0.04; METALLIC = 0.0; SPECULAR = 0.65; NORMAL = normalize(NORMAL + vec3(bd.xy, 0.0) * 0.25); ALPHA = clamp(F * 0.6 + 0.34 + bd.z * 0.12, 0.0, 0.95); EMISSION = city_light(wp, n, 0.02);
	FOG = air(wp, CAMERA_POSITION_WORLD); }
