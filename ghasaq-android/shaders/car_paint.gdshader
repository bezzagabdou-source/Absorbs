shader_type spatial;
render_mode cull_back;
#include "common.gdshaderinc"
uniform vec3 paint : source_color = vec3(0.9, 0.6, 0.0); uniform float flake = 0.4; uniform float coat = 1.0;
varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	float fr = pow(1.0 - clamp(dot(n, V), 0.0, 1.0), 2.2); vec3 c = mix(paint * 0.8, paint * 0.3, fr); vec3 bd = beads(lp, ln, 26.0) * g_wet * 0.35 * smoothstep(7.0, 3.0, length(CAMERA_POSITION_WORLD - wp)); ALBEDO = c; METALLIC = flake; ROUGHNESS = 0.34; CLEARCOAT = coat; CLEARCOAT_ROUGHNESS = 0.035; NORMAL = normalize(NORMAL + vec3(bd.xy, 0.0) * 0.3); EMISSION = c * city_light(wp, n, 0.42) + bd.z * 0.012 * (g_amb.x + 0.3);
	FOG = air(wp, CAMERA_POSITION_WORLD); }
