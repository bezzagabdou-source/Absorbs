// Light and air of the city, shared by every surface.
global uniform float g_time; global uniform float g_wet; global uniform float g_rain; global uniform float g_night; global uniform float g_lamp; global uniform float g_windows; global uniform float g_wind; global uniform float g_hl; global uniform float g_fog_k; global uniform float g_sky_gain; global uniform float g_sky_sat; global uniform float g_refl_on; global uniform float g_under;
global uniform vec3 g_sun_dir; global uniform vec3 g_sun_col; global uniform vec3 g_amb; global uniform vec3 g_fog_col; global uniform vec3 g_fog_sun; global uniform vec3 g_sun_disc; global uniform vec3 g_hl_pos; global uniform vec3 g_hl_dir;
global uniform vec3 g_sh0; global uniform vec3 g_sh1; global uniform vec3 g_sh2; global uniform vec3 g_sh3; global uniform vec3 g_sh4; global uniform vec3 g_sh5; global uniform vec3 g_sh6; global uniform vec3 g_sh7; global uniform vec3 g_sh8;
uniform sampler2D t_noise : filter_linear_mipmap, repeat_enable;
uniform sampler2D t_sky : source_color, filter_linear_mipmap, repeat_enable;
float hash21(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
vec3 sky_color(vec3 d, float blur) { vec2 uv = vec2(atan(d.z, d.x) / 6.2831853 + 0.5, clamp((0.5 - asin(clamp(d.y, -1.0, 1.0)) / 3.14159265) / 0.56, 0.002, 0.998)); vec3 s = textureLod(t_sky, uv, blur).rgb; vec3 h = s / max(1.004 - s, vec3(0.02)); float L = dot(h, vec3(0.3, 0.55, 0.15)); return mix(vec3(L), h, g_sky_sat) * g_sky_gain; }
#ifndef SKY
uniform sampler2D t_lamp : filter_linear, repeat_disable;
varying vec3 wp; varying vec3 wn;
/** street lamps from the baked map plus the player's headlights */
vec3 city_light(vec3 p, vec3 n, float k) { vec3 l = texture(t_lamp, p.xz / 1240.0 + 0.5).rgb; vec3 lit = l * l * g_lamp * exp(max(p.y - 3.5, 0.0) * -0.32) * (n.y * 0.32 + 0.68); vec3 v = p - g_hl_pos; float d = max(length(v), 0.3); vec3 w = v / d; float c = dot(normalize(vec3(w.x, w.y * 1.9, w.z)), g_hl_dir); lit += vec3(1.0, 0.95, 0.84) * smoothstep(0.8, 0.985, c) * g_hl * clamp(dot(n, -w) + 0.16, 0.0, 1.0) * 34.0 / (d * d * 0.05 + d * 0.6 + 6.0); return lit * k; }
/** the whole sky on a matt surface, nine colours */
vec3 sky_light(vec3 n) { return max(g_sh0 + g_sh1 * n.y + g_sh2 * n.z + g_sh3 * n.x + g_sh4 * n.x * n.y + g_sh5 * n.y * n.z + g_sh6 * (n.z * n.z * 3.0 - 1.0) + g_sh7 * n.x * n.z + g_sh8 * (n.x * n.x - n.y * n.y), vec3(0.0)); }
/** clear air; only the last stretch before the horizon melts */
vec4 air(vec3 p, vec3 cam) { vec3 v = p - cam; float d = length(v); vec3 dir = v / max(d, 0.001); float low = exp(max(p.y, 0.0) * -0.011) * 0.8 + 0.2; float f = clamp(1.0 - exp(-d * g_fog_k * low) + smoothstep(380.0, 900.0, d) * 0.4, 0.0, 1.0); return vec4(mix(g_fog_col, g_fog_sun, pow(clamp(dot(dir, g_sun_dir), 0.0, 1.0), 5.0)), f); }
/** a normal map needs no tangents: the screen tells how the picture lies on the wall */
vec3 bump(vec3 n, vec3 v, vec2 uv, vec2 m) { vec3 d1 = dFdx(v), d2 = dFdy(v); vec2 u1 = dFdx(uv), u2 = dFdy(uv); float side = sign(dot(cross(d1, d2), n)); vec3 a = cross(d2, n), b = cross(n, d1); vec3 T = a * u1.x + b * u2.x, B = a * u1.y + b * u2.y; float k = max(dot(T, T), dot(B, B)); float s = k > 0.0 ? inversesqrt(k) * side : 0.0; return normalize(T * (m.x * s) - B * (m.y * s) + n * sqrt(max(0.05, 1.0 - dot(m, m)))); }
/** warm, varied rooms behind glass: each cell is a flat with its own switch and curtains */
vec3 rooms(vec3 p, vec3 n, vec2 cell, float density) { bool sx = abs(n.x) > abs(n.z); float along = sx ? p.z : p.x; vec2 q = vec2(along / cell.x, p.y / cell.y), c = floor(q), f = fract(q); float side = floor((sx ? p.x : p.z) / 18.0); float h = hash21(c + side * 13.7), h2 = hash21(c + 31.7 + side); float on = step(1.0 - density, h); vec3 tone = mix(mix(vec3(1.0, 0.56, 0.24), vec3(1.0, 0.78, 0.5), h2), vec3(0.62, 0.8, 1.0), step(0.86, h2)); float fade = smoothstep(0.0, 0.12, f.x) * smoothstep(1.0, 0.88, f.x) * smoothstep(0.02, 0.2, f.y); return tone * on * (fade * 0.7 + 0.3) * (f.y * 0.7 + 0.35) * (h2 * 0.8 + 0.5) * smoothstep(1.2, 2.2, p.y); }
/** beads of water on paint and glass */
vec3 beads(vec3 p, vec3 n, float scale) { vec3 a = abs(n); vec2 q = (a.y > max(a.x, a.z) ? p.xz : a.x > a.z ? p.zy : p.xy) * scale; vec3 o = vec3(0.0); for (int i = 0; i < 2; i++) { vec2 s = q * (i == 1 ? 1.9 : 1.0) + float(i) * 3.7, c = floor(s), f = fract(s) - 0.5; float h = hash21(c), h2 = hash21(c + 5.2); vec2 v = f - (vec2(h, h2) - 0.5) * 0.55; float r = h * 0.17 + 0.06, d = length(v), k = smoothstep(r, r * 0.7, d) * step(0.25, h2); o += vec3(v / r * k * 0.75, k); } return o; }
#endif
