shader_type canvas_item;
// the last touch over the 3D picture: edge restore, speed blur towards the horizon, darker corners, film grain
uniform sampler2D screen : hint_screen_texture, filter_linear, repeat_disable; uniform float blur = 0.0; uniform float sharp = 0.2;
void fragment() { vec2 uv = SCREEN_UV, px = SCREEN_PIXEL_SIZE; vec3 c0 = textureLod(screen, uv, 0.0).rgb, n = textureLod(screen, uv - vec2(0.0, px.y), 0.0).rgb, s = textureLod(screen, uv + vec2(0.0, px.y), 0.0).rgb, e = textureLod(screen, uv + vec2(px.x, 0.0), 0.0).rgb, w = textureLod(screen, uv - vec2(px.x, 0.0), 0.0).rgb; vec3 c = clamp(c0 + (c0 * 4.0 - n - s - e - w) * sharp, min(min(n, s), min(min(e, w), c0)), max(max(n, s), max(max(e, w), c0)));
	vec2 dir = uv - vec2(0.5, 0.46); float k = blur * smoothstep(0.16, 0.75, length(dir * vec2(1.25, 1.0))); if (k > 0.0005) { vec3 a = c; for (int i = 1; i < 6; i++) a += textureLod(screen, uv - dir * k * float(i) / 6.0, 0.0).rgb; c = a / 6.0; }
	vec2 v = uv - 0.5; c *= 1.0 - dot(v, v) * 0.62; c += (fract(sin(dot(uv * vec2(931.3, 677.7) + fract(TIME), vec2(12.9, 78.2))) * 43758.5) - 0.5) * 0.012; COLOR = vec4(c, 1.0); }
