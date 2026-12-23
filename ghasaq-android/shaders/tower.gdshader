shader_type spatial;
render_mode cull_back;
#include "common.gdshaderinc"
uniform float kind = 0.0;
varying vec3 lp; varying vec3 ln;
void vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);
	vec3 p = wp; float wall = smoothstep(0.6, 0.4, abs(n.y)), along = abs(n.x) > abs(n.z) ? p.z : p.x, u = along / 1.55, v = p.y / 3.7, fx = abs(fract(u) - 0.5), fy = fract(v), d = length(CAMERA_POSITION_WORLD - p), soft = clamp(d / 900.0, 0.02, 0.35); float mull = smoothstep(0.455 - soft, 0.47, fx) * smoothstep(420.0, 120.0, d), span = smoothstep(0.74 - soft * 0.3, 0.77, fy), frame = max(mull, span) * wall + 1.0 - wall, h = hash21(vec2(floor(u), floor(v)));
	vec3 base = mix(vec3(0.075, 0.062, 0.055), vec3(0.05, 0.075, 0.09), kind), mc = mix(vec3(0.34, 0.29, 0.25), vec3(0.3, 0.32, 0.35), kind); ALBEDO = mix(base * (h * 0.5 + 0.75), mc, frame); ROUGHNESS = mix(h * 0.07 + 0.07, 0.5, frame); METALLIC = mix(0.75, 0.35, frame); float off = floor(v) * 3.1 + floor(u / 4.0), row = hash21(vec2(floor(v), floor(along / 24.0))), on = step(1.0 - g_windows * 0.42, hash21(vec2(off, floor(u / 3.0))) * 0.6 + row * 0.4); EMISSION = mix(vec3(1.0, 0.72, 0.42), vec3(0.72, 0.86, 1.0), step(0.6, row)) * on * (1.0 - frame) * (fy * 0.6 + 0.4) * g_windows * (h * 0.6 + 0.5) + ALBEDO * city_light(p, n, 1.0);
	FOG = air(wp, CAMERA_POSITION_WORLD); }
