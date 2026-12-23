shader_type spatial;
render_mode unshaded, blend_mix, depth_test_disabled, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled;
// soft contact darkness where surfaces meet: under cars, along kerbs, in the corners of buildings (high quality only)
uniform sampler2D depth : hint_depth_texture, filter_nearest, repeat_disable;
void vertex() { POSITION = vec4(VERTEX.xy, 1.0, 1.0); }
vec3 at(vec2 uv, mat4 inv) { vec4 p = inv * vec4(uv * 2.0 - 1.0, textureLod(depth, uv, 0.0).r, 1.0); return p.xyz / p.w; }
void fragment() { vec3 p = at(SCREEN_UV, INV_PROJECTION_MATRIX); float a = 0.0; float far = smoothstep(60.0, 25.0, -p.z);
	if (far > 0.0) { vec2 px = 1.0 / VIEWPORT_SIZE; vec3 r = at(SCREEN_UV + vec2(px.x, 0.0), INV_PROJECTION_MATRIX) - p, l = p - at(SCREEN_UV - vec2(px.x, 0.0), INV_PROJECTION_MATRIX), u = at(SCREEN_UV - vec2(0.0, px.y), INV_PROJECTION_MATRIX) - p, d = p - at(SCREEN_UV + vec2(0.0, px.y), INV_PROJECTION_MATRIX);
		vec3 n = normalize(cross(abs(r.z) < abs(l.z) ? r : l, abs(u.z) < abs(d.z) ? u : d)); if (n.z < 0.0) n = -n; float R = 0.75; vec2 k = vec2(PROJECTION_MATRIX[0][0], PROJECTION_MATRIX[1][1]) * R / -p.z * 0.5; k *= min(1.0, 0.14 / max(k.x, 0.001)); float t = fract(52.9829189 * fract(dot(FRAGCOORD.xy, vec2(0.06711056, 0.00583715)))) * 6.2831;
		for (int i = 0; i < 9; i++) { float s = (float(i) + 0.6) / 9.0, w = t + float(i) * 2.4; vec3 v = at(SCREEN_UV + vec2(cos(w), sin(w)) * k * s, INV_PROJECTION_MATRIX) - p; float m = dot(v, v); a += max(dot(v, n) - 0.02 + p.z * 0.0012, 0.0) / (m + 0.02) * max(1.0 - m / (R * R), 0.0); } a = clamp(a * 0.2, 0.0, 0.62) * far; }
	ALBEDO = vec3(0.0); ALPHA = a; }
