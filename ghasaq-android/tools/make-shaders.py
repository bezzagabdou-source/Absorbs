#!/usr/bin/env python3
"""Writes the shader files of the phone game. One short file per look; the shared mathematics is in the .gdshaderinc files."""
import itertools, pathlib
D = pathlib.Path(__file__).resolve().parent.parent / 'shaders'
MATT = 'ambient_light_disabled, specular_disabled, diffuse_lambert'
def put(name, mode, body): (D / f'{name}.gdshader').write_text(f'shader_type spatial;\nrender_mode {mode};\n{body}\n')
def surf(name, defs, mode): put(name, mode, ''.join(f'#define {d}\n' for d in defs) + '#include "surface.gdshaderinc"')
# objects: photo / relief / gloss map / instance colour, matt or shiny, one or two sided
for m, n, r, i, matt in itertools.product((0, 1), repeat=5):
    if matt and r: continue
    if (n or r) and not m: continue
    d = [x for x, on in (('MAP', m), ('NOR', n), ('RM', r), ('INST', i), ('MATT', matt)) if on]
    surf('object_' + ''.join(c for c, on in zip('mnrit', (m, n, r, i, matt)) if on), d, 'cull_disabled' + (', ' + MATT if matt else ''))
surf('flat', ['FLAT', 'MATT'], 'cull_disabled, ' + MATT)
surf('leaf', ['MAP', 'MATT', 'F_LEAF'], 'cull_disabled, alpha_to_coverage, ' + MATT)
surf('bark', ['MAP', 'MATT', 'F_BARK'], MATT)
for n in (0, 1): surf('mask' + 'n' * n, ['MAP', 'INST', 'MATT', 'F_MASK'] + ['NOR'] * n, 'cull_disabled, ' + MATT); surf('lobby' + 'n' * n, ['MAP', 'MATT', 'F_LOBBY'] + ['NOR'] * n, 'cull_disabled, ' + MATT)
surf('rooms', ['MAP', 'F_ROOMS'], 'cull_disabled')
surf('blend', ['MAP', 'BLEND'], 'cull_disabled, depth_draw_never')
surf('lantern', ['MAP', 'BLEND', 'F_LANTERN'], 'cull_disabled, depth_draw_never')
surf('graffiti', ['MAP', 'MATT', 'BLEND', 'F_GRAFFITI'], 'depth_draw_never, ' + MATT)
for k in ('ROAD', 'PAVEMENT', 'KERB', 'PLAZA', 'GRASS'): put(k.lower(), MATT, f'#define {k}\n#define TAPS\n#include "ground.gdshaderinc"')
put('paint_lines', MATT, '#define ROAD\n#define PAINT\n#define TAPS\n#include "ground.gdshaderinc"')
V = 'varying vec3 lp; varying vec3 ln;\nvoid vertex() { lp = VERTEX; ln = NORMAL; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }\n'
def look(name, mode, uni, frag): put(name, mode, f'#include "common.gdshaderinc"\n{uni}\n{V}void fragment() {{ vec3 n = normalize(FRONT_FACING ? wn : -wn), V = normalize(CAMERA_POSITION_WORLD - wp);\n{frag}\n\tFOG = air(wp, CAMERA_POSITION_WORLD); }}')
look('sea', MATT, '', '''	vec2 p = wp.xz; vec2 a = texture(t_noise, p * 0.021 + g_time * vec2(0.006, 0.003)).rb, b = texture(t_noise, p * 0.067 - g_time * vec2(0.004, 0.009)).rb, c = texture(t_noise, p * 0.23 + g_time * vec2(-0.012, 0.016)).rb; vec2 q = ((a + b + c * 0.7) / 2.7 - 0.5) * 1.15; vec3 nn = normalize(vec3(q.x, 1.0, q.y)), r = reflect(-V, nn); float F = pow(1.0 - clamp(dot(nn, V), 0.0, 1.0), 4.0) * 0.9 + 0.06, s = pow(clamp(dot(nn, normalize(V + g_sun_dir)), 0.0, 1.0), 260.0) * 3.2; ALBEDO = vec3(0.0006, 0.0024, 0.0037); EMISSION = vec3(0.012, 0.03, 0.04) * g_amb * 2.2 + sky_color(normalize(vec3(r.x, abs(r.y) + 0.02, r.z)), 2.0) * F + g_sun_col * s;''')
look('glass', 'cull_disabled', '', '	ALBEDO = vec3(0.028, 0.036, 0.045); ROUGHNESS = 0.07; METALLIC = 0.55; EMISSION = rooms(wp, n, vec2(3.1, 3.2), g_windows * 0.34 + 0.04) * g_windows * 1.5 + city_light(wp, n, 0.03);')
look('tower', 'cull_back', 'uniform float kind = 0.0;', '''	vec3 p = wp; float wall = smoothstep(0.6, 0.4, abs(n.y)), along = abs(n.x) > abs(n.z) ? p.z : p.x, u = along / 1.55, v = p.y / 3.7, fx = abs(fract(u) - 0.5), fy = fract(v), d = length(CAMERA_POSITION_WORLD - p), soft = clamp(d / 900.0, 0.02, 0.35); float mull = smoothstep(0.455 - soft, 0.47, fx) * smoothstep(420.0, 120.0, d), span = smoothstep(0.74 - soft * 0.3, 0.77, fy), frame = max(mull, span) * wall + 1.0 - wall, h = hash21(vec2(floor(u), floor(v)));
	vec3 base = mix(vec3(0.075, 0.062, 0.055), vec3(0.05, 0.075, 0.09), kind), mc = mix(vec3(0.34, 0.29, 0.25), vec3(0.3, 0.32, 0.35), kind); ALBEDO = mix(base * (h * 0.5 + 0.75), mc, frame); ROUGHNESS = mix(h * 0.07 + 0.07, 0.5, frame); METALLIC = mix(0.75, 0.35, frame); float off = floor(v) * 3.1 + floor(u / 4.0), row = hash21(vec2(floor(v), floor(along / 24.0))), on = step(1.0 - g_windows * 0.42, hash21(vec2(off, floor(u / 3.0))) * 0.6 + row * 0.4); EMISSION = mix(vec3(1.0, 0.72, 0.42), vec3(0.72, 0.86, 1.0), step(0.6, row)) * on * (1.0 - frame) * (fy * 0.6 + 0.4) * g_windows * (h * 0.6 + 0.5) + ALBEDO * city_light(p, n, 1.0);''')
# traffic light lenses: the state comes with the instance
put('lens', 'cull_back', '''#include "common.gdshaderinc"
varying float y; varying vec4 on;
void vertex() { y = VERTEX.y; on = INSTANCE_CUSTOM; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; }
void fragment() { float r = step(6.82, y), g = step(y, 6.53), a = 1.0 - r - g; ALBEDO = vec3(0.0015); ROUGHNESS = 0.35; EMISSION = (vec3(1.0, 0.03, 0.01) * r * on.x + vec3(1.0, 0.42, 0.02) * a * on.y + vec3(0.03, 1.0, 0.42) * g * on.z) * 3.2 + 0.004; FOG = air(wp, CAMERA_POSITION_WORLD); }''')
AD = '''uniform sampler2D t_ads : source_color, filter_linear_mipmap_anisotropic, repeat_disable; uniform float moving = 0.0;
vec3 ad(float k, vec2 u, float e) { float i = mod(k, 6.0); return texture(t_ads, vec2((u.x * (1.0 - e) + e * 0.5 + mod(i, 2.0)) * 0.5, (u.y * (1.0 - e * 2.0) + e + floor(i / 2.0)) * 0.25)).rgb; }'''
look('screen', 'cull_disabled', AD, '''	float t = g_time * 0.16 * moving, k = floor(t) + UV2.x, w = smoothstep(0.86, 1.0, fract(t)) * moving; vec3 img = UV.x < w ? ad(k + 1.0, UV, 0.002) : ad(k, UV, 0.002); float led = moving > 0.5 ? sin(UV.x * 420.0) * sin(UV.y * 230.0) * 0.12 + 0.95 : 1.0; ALBEDO = img * 0.25; ROUGHNESS = 0.35; EMISSION = img * led * (g_night * 0.7 + mix(0.5, 0.85, moving));''')
look('wall_ad', 'cull_disabled, depth_draw_never', AD, '''	float wear = smoothstep(0.3, 0.52, texture(t_noise, vec2(wp.x + wp.z, wp.y) * 0.13).b), mortar = smoothstep(0.02, 0.1, abs(fract(wp.y * 3.7) - 0.5)) * 0.14 + 0.86; vec3 a = ad(UV2.x, UV, 0.004) * mortar * 0.72; ALBEDO = a; ROUGHNESS = 0.85; EMISSION = a * city_light(wp, n, 1.1) + a * (g_night * 0.12 + 0.03); ALPHA = wear * 0.55 + 0.4;''')
put('sign', 'unshaded, blend_add, depth_draw_never, cull_disabled, fog_disabled', '''#include "common.gdshaderinc"
uniform sampler2D t_map : source_color, filter_linear_mipmap;
void fragment() { ALBEDO = texture(t_map, UV).rgb * (g_night * 1.6 + 1.1) * (g_lamp * 0.35 + 0.75); }''')
# ---- cars
look('car_paint', 'cull_back', 'uniform vec3 paint : source_color = vec3(0.9, 0.6, 0.0); uniform float flake = 0.4; uniform float coat = 1.0;', '''	float fr = pow(1.0 - clamp(dot(n, V), 0.0, 1.0), 2.2); vec3 c = mix(paint * 0.8, paint * 0.3, fr); vec3 bd = beads(lp, ln, 26.0) * g_wet * 0.35 * smoothstep(7.0, 3.0, length(CAMERA_POSITION_WORLD - wp)); ALBEDO = c; METALLIC = flake; ROUGHNESS = 0.34; CLEARCOAT = coat; CLEARCOAT_ROUGHNESS = 0.035; NORMAL = normalize(NORMAL + vec3(bd.xy, 0.0) * 0.3); EMISSION = c * city_light(wp, n, 0.42) + bd.z * 0.012 * (g_amb.x + 0.3);''')
look('car_glass', 'cull_disabled, depth_draw_never', '', '''	float F = pow(1.0 - clamp(abs(dot(n, V)), 0.0, 1.0), 3.0); vec3 bd = beads(lp, ln, 20.0) * g_wet; ALBEDO = vec3(0.012, 0.016, 0.018); ROUGHNESS = 0.04; METALLIC = 0.0; SPECULAR = 0.65; NORMAL = normalize(NORMAL + vec3(bd.xy, 0.0) * 0.25); ALPHA = clamp(F * 0.6 + 0.34 + bd.z * 0.12, 0.0, 0.95); EMISSION = city_light(wp, n, 0.02);''')
look('car_glass_far', 'cull_disabled', '', '	ALBEDO = vec3(0.016, 0.02, 0.024); ROUGHNESS = 0.05; METALLIC = 0.4; EMISSION = city_light(wp, n, 0.02);')
LU = 'uniform float u_head = 0.0; uniform float u_brake = 0.0; uniform float u_rev = 0.0; uniform vec2 u_ind = vec2(0.0);'
look('car_lights', 'cull_disabled', 'uniform sampler2D t_map : source_color, filter_linear_mipmap; ' + LU, '''	vec3 c = texture(t_map, UV).rgb; float front = step(0.0, lp.z), rear = 1.0 - front, red = clamp((c.r - max(c.g, c.b)) * 4.0, 0.0, 1.0), orange = clamp((c.r - c.b) * 3.0, 0.0, 1.0) * step(c.r * 0.3, c.g) * step(c.b * 1.6, c.g), white = smoothstep(0.25, 0.75, c.g) * (1.0 - red), ind = (lp.x > 0.0 ? u_ind.x : u_ind.y) * step(0.5, fract(g_time * 1.45)); ALBEDO = c * 0.7; ROUGHNESS = 0.08; METALLIC = 0.1; EMISSION = vec3(1.0, 0.93, 0.8) * white * front * u_head * 7.0 + vec3(1.0, 0.02, 0.015) * (red + c.r * 0.15) * rear * (u_brake * 9.0 + u_head * 1.3) + vec3(0.9, 0.95, 1.0) * white * rear * u_rev * 5.0 + vec3(1.0, 0.36, 0.02) * orange * ind * 7.0 + c * city_light(wp, n, 0.5);''')
for name, e in (('head', 'vec3(0.82, 0.92, 1.0) * (u_head * 8.0 + 0.25)'), ('brake', 'vec3(1.0, 0.015, 0.01) * (u_brake * 9.0 + u_head * 1.6 + 0.06)'), ('signal', 'vec3(1.0, 0.4, 0.02) * ((lp.x > 0.0 ? u_ind.x : u_ind.y) * step(0.5, fract(g_time * 1.45)) * 6.0 + 0.05)'), ('dash', 'vec3(1.0, 0.42, 0.12) * 0.5')): look('car_' + name, 'cull_disabled', LU, f'	ALBEDO = vec3(0.02); ROUGHNESS = 0.2; EMISSION = {e};')
look('car_mirror', 'cull_disabled', '', '	ALBEDO = vec3(0.85); ROUGHNESS = 0.02; METALLIC = 1.0;')
# ---- people: the walk is a picture, one row of pixels per frame
put('person', MATT, '''#include "common.gdshaderinc"
uniform sampler2D t_map : source_color, filter_linear_mipmap; uniform sampler2D t_pos : filter_nearest, repeat_disable; uniform sampler2D t_dir : filter_nearest, repeat_disable; uniform int verts = 3000; uniform int frames = 28; uniform int wide = 1024; varying float tone;
ivec2 at(int v, int f) { int i = v + f * verts; return ivec2(i % wide, i / wide); }
void vertex() { float fr = fract(INSTANCE_CUSTOM.x) * float(frames); int a = int(floor(fr)), b = (a + 1) % frames; VERTEX = mix(texelFetch(t_pos, at(VERTEX_ID, a), 0).xyz, texelFetch(t_pos, at(VERTEX_ID, b), 0).xyz, fract(fr)); NORMAL = normalize(texelFetch(t_dir, at(VERTEX_ID, a), 0).xyz * 2.0 - 1.0); tone = INSTANCE_CUSTOM.y; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = normalize(mat3(MODEL_MATRIX) * NORMAL); }
void fragment() { vec3 n = normalize(wn), c = texture(t_map, UV).rgb * tone; ALBEDO = c; EMISSION = c * (city_light(wp, n, 1.0) + sky_light(n)); FOG = air(wp, CAMERA_POSITION_WORLD); }''')
# ---- weather and effects
FX = 'unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled'
put('rain', FX + ', blend_add', '''#include "common.gdshaderinc"
uniform vec3 rel = vec3(0.0); uniform float share = 1.0; varying float vis; varying float dist;
float h1(float n) { return fract(sin(n * 91.3458) * 47453.5453); }
void vertex() { float id = float(VERTEX_ID / 4); vec3 r = vec3(h1(id + 1.7), h1(id + 37.1), h1(id + 83.9)), B = vec3(26.0, 15.0, 26.0); float fall = r.y * 4.0 + 17.0; vec3 wind = vec3(g_wind * 1.4, 0.0, g_wind * 0.8), v = vec3(wind.x, -fall, wind.z), base = CAMERA_POSITION_WORLD - B * 0.5, p = fract((r * B + v * g_time - base) / B) * B + base, dir = normalize(v - rel), to = p - CAMERA_POSITION_WORLD; dist = length(to); vec3 side = normalize(cross(dir, to / max(dist, 0.01))); float w = 0.0036 + dist * 0.00035, len = 0.5 + length(rel) * 0.016; vec3 q = p + side * VERTEX.x * w * 2.0 + dir * VERTEX.y * len; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(q, 1.0); vis = smoothstep(0.0, 1.0, g_rain) * smoothstep(g_rain, g_rain - 0.05, r.x * 0.98); }
void fragment() { ALBEDO = vec3(0.62, 0.62, 0.68) * (g_amb * 1.6 + g_lamp * vec3(0.07, 0.045, 0.028) + g_sun_col * 0.05) + 0.02; ALPHA = vis * smoothstep(1.2, 3.0, dist) * smoothstep(13.5, 9.0, dist) * smoothstep(0.0, 0.3, UV.y) * smoothstep(1.0, 0.7, UV.y) * 0.36 * (1.0 - g_under); }''')
B = 'varying vec4 col; varying vec2 q;\n'
put('mote', FX, '''#include "common.gdshaderinc"
''' + B + '''void vertex() { q = VERTEX.xy; vec4 A = vec4(MODEL_MATRIX[3].xyz, MODEL_MATRIX[0].x); col = INSTANCE_CUSTOM; wp = A.xyz; float c = cos(col.w), s = sin(col.w); vec3 mv = (VIEW_MATRIX * vec4(A.xyz, 1.0)).xyz; mv.xy += vec2(q.x * c - q.y * s, q.x * s + q.y * c) * A.w * 0.5; POSITION = PROJECTION_MATRIX * vec4(mv, 1.0); }
void fragment() { float r = length(q), spark = smoothstep(1.5, 2.0, col.x), n = texture(t_noise, (q * 0.5 + 0.5) * 0.3 + col.z).b; vec3 L = texture(t_lamp, wp.xz / 1240.0 + 0.5).rgb, lit = g_amb * 1.25 + g_sun_col * 0.12 + L * L * g_lamp * 0.55 + 0.02; ALBEDO = mix(lit * vec3(0.82, 0.84, 0.88), vec3(9.0, 4.2, 1.2), spark); float soft = smoothstep(1.0, 0.1, r) * smoothstep(0.25, 0.7, n + (1.0 - r) * 0.5); ALPHA = clamp(mix(soft, smoothstep(1.0, 0.3, r), spark) * col.y, 0.0, 1.0); }''')
put('halo', FX + ', blend_add', '''#include "common.gdshaderinc"
uniform float lamps = 0.0;
''' + B + '''void vertex() { q = VERTEX.xy; col = INSTANCE_CUSTOM; float s = MODEL_MATRIX[0].x; vec3 mv = (VIEW_MATRIX * vec4(MODEL_MATRIX[3].xyz, 1.0)).xyz; mv *= 1.0 - 0.35 / max(-mv.z, 1.0); float grow = clamp(-mv.z * 0.012, 0.6, 3.2); col.rgb *= clamp(exp(mv.z * g_fog_k * 1.1), 0.0, 1.0); if (lamps > 0.5) { col.rgb *= min(g_lamp * 0.5, 1.0); if (g_lamp < 0.05 || -mv.z > 330.0) s = 0.0; } mv.xy += q * s * grow; POSITION = PROJECTION_MATRIX * vec4(mv, 1.0); }
void fragment() { float r = length(q); ALBEDO = col.rgb; float k = smoothstep(1.0, 0.0, r); ALPHA = k * k * k * 0.55 + smoothstep(0.24, 0.08, r) * col.w * 0.45; }''')
put('pool', FX + ', blend_add', '''#include "common.gdshaderinc"
''' + B + '''void vertex() { q = vec2(VERTEX.x, VERTEX.y * 0.5 + 0.5); col = INSTANCE_CUSTOM; float a = MODEL_MATRIX[0].x, c = cos(a), s = sin(a), lx = VERTEX.x * col.w, lz = (VERTEX.y + 1.0) * col.w * 1.5; vec3 o = MODEL_MATRIX[3].xyz; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(o.x + lx * c + lz * s, o.y, o.z - lx * s + lz * c, 1.0); POSITION.z += 0.00004 * POSITION.w; }
void fragment() { float x = abs(q.x), y = q.y; ALBEDO = col.rgb; ALPHA = smoothstep(y * 0.8 + 0.24, 0.0, x) * smoothstep(0.0, 0.12, y) * smoothstep(1.0, 0.15, y) * 0.5; }''')
put('blob', FX, '''#include "common.gdshaderinc"
''' + B + '''void vertex() { q = VERTEX.xy; col = INSTANCE_CUSTOM; float a = MODEL_MATRIX[0].x, c = cos(a), s = sin(a), lx = VERTEX.x * col.x, lz = VERTEX.y * col.y; vec3 o = MODEL_MATRIX[3].xyz; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(o.x + lx * c + lz * s, o.y, o.z - lx * s + lz * c, 1.0); POSITION.z += 0.00004 * POSITION.w; }
void fragment() { float pad = min(col.x * 0.45, 0.6); vec2 e = abs(q) * col.xy - (col.xy - pad); float sd = length(max(e, vec2(0.0))) + min(max(e.x, e.y), 0.0), k = clamp((pad - sd) / (pad * 1.5), 0.0, 1.0); ALBEDO = vec3(0.0); ALPHA = k * k * (3.0 - k * 2.0) * col.z; }''')
put('skid', FX, '''#include "common.gdshaderinc"
varying float a;
void vertex() { a = mix(INSTANCE_CUSTOM.x, INSTANCE_CUSTOM.y, VERTEX.z + 0.5); POSITION = PROJECTION_MATRIX * MODELVIEW_MATRIX * vec4(VERTEX, 1.0); POSITION.z += 0.00003 * POSITION.w; }
void fragment() { ALBEDO = vec3(0.006); ALPHA = a * 0.72 * (1.0 - g_wet * 0.65); }''')
put('beam', FX + ', blend_add', '''#include "common.gdshaderinc"
uniform float next = 0.0; varying float y;
void vertex() { y = VERTEX.y; }
void fragment() { float u = 1.0 - clamp(y / 9.0, 0.0, 1.0); ALBEDO = mix(vec3(1.0, 0.5, 0.2), vec3(0.5, 0.75, 1.0), next) * (g_night * 0.5 + 1.1); float st = smoothstep(0.86, 1.0, abs(sin(y * 2.4 - g_time * 3.5))); ALPHA = (u * u * 0.42 + st * u * 0.22) * mix(1.0, 0.4, next) * (fract(UV.x * 20.0) * 0.25 + 0.75); }''')
(D / 'sky.gdshader').write_text('''shader_type sky;
#define SKY
#include "common.gdshaderinc"
uniform sampler2D t_light : filter_linear, repeat_enable; uniform float gain = 1.0;
void sky() { vec3 d = EYEDIR;
	if (AT_CUBEMAP_PASS) { COLOR = min(textureLod(t_light, vec2(atan(d.z, d.x) / 6.2831853 + 0.5, 0.5 - asin(clamp(d.y, -1.0, 1.0)) / 3.14159265), 0.0).rgb, vec3(30.0)) * gain; }
	else { vec3 c = sky_color(d, 0.0); float sd = clamp(dot(d, g_sun_dir), 0.0, 1.0); c += g_sun_disc * (smoothstep(0.99965, 0.9999, sd) + pow(sd, 900.0) * 0.05 + pow(sd, 60.0) * 0.006); float az = atan(d.z, d.x), n1 = textureLod(t_noise, vec2(az * 0.95, d.y * 2.2 - g_time * 0.0022), 0.0).b, n2 = textureLod(t_noise, vec2(az * 2.1 + g_time * 0.001, d.y * 4.0), 0.0).b; float smoke = smoothstep(0.42, 0.72, n1 * 0.65 + n2 * 0.35) * smoothstep(0.42, 0.02, abs(d.y)) * 0.14; c = mix(c, g_fog_col * 0.62, smoke); c = mix(c, mix(g_fog_col, g_fog_sun, pow(sd, 5.0)), exp(max(d.y, 0.0) * -20.0) * 0.7); COLOR = mix(c, g_fog_col * 0.8, g_rain * (smoothstep(-0.05, 0.6, d.y) * 0.2 + 0.14)); } }
''')
(D / 'post.gdshader').write_text('''shader_type canvas_item;
// the last touch over the 3D picture: edge restore, speed blur towards the horizon, darker corners, film grain
uniform sampler2D screen : hint_screen_texture, filter_linear, repeat_disable; uniform float blur = 0.0; uniform float sharp = 0.2;
uniform float drops = 0.0; uniform float clock = 0.0;
float h21(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
// beads on the lens: they land, hold for a moment, then run down and dry
vec2 lens(vec2 uv, float aspect) { vec2 o = vec2(0.0); for (int i = 0; i < 2; i++) { float s = i == 0 ? 7.0 : 13.0; vec2 q = uv * vec2(aspect, 1.0) * s + float(i) * 5.3; vec2 c = floor(q); float h = h21(c), k = h21(c + 9.1), t = fract(clock * (0.09 + h * 0.08) + k); vec2 f = fract(q) - 0.5 - (vec2(k, h) - 0.5) * 0.6; f.y -= max(t - 0.6, 0.0) * 0.7; float r = (0.05 + 0.13 * h * h) * smoothstep(0.0, 0.05, t) * smoothstep(1.0, 0.75, t) * step(0.62, k); float d = length(f * vec2(1.0, 0.85)); if (r > 0.002 && d < r) o += f / r * sqrt(max(1.0 - d / r, 0.0)) * (i == 0 ? 0.045 : 0.028); } return o; }
void fragment() { vec2 uv = SCREEN_UV, px = SCREEN_PIXEL_SIZE; if (drops > 0.01) uv -= lens(uv, px.y / px.x) * drops; vec3 c0 = textureLod(screen, uv, 0.0).rgb, n = textureLod(screen, uv - vec2(0.0, px.y), 0.0).rgb, s = textureLod(screen, uv + vec2(0.0, px.y), 0.0).rgb, e = textureLod(screen, uv + vec2(px.x, 0.0), 0.0).rgb, w = textureLod(screen, uv - vec2(px.x, 0.0), 0.0).rgb; vec3 c = clamp(c0 + (c0 * 4.0 - n - s - e - w) * sharp, min(min(n, s), min(min(e, w), c0)), max(max(n, s), max(max(e, w), c0)));
	vec2 dir = uv - vec2(0.5, 0.46); float k = blur * smoothstep(0.16, 0.75, length(dir * vec2(1.25, 1.0))); if (k > 0.0005) { vec3 a = c; for (int i = 1; i < 6; i++) a += textureLod(screen, uv - dir * k * float(i) / 6.0, 0.0).rgb; c = a / 6.0; }
	vec2 v = uv - 0.5; c *= 1.0 - dot(v, v) * 0.62; c += (fract(sin(dot(uv * vec2(931.3, 677.7) + fract(TIME), vec2(12.9, 78.2))) * 43758.5) - 0.5) * 0.012; COLOR = vec4(c, 1.0); }
''')
(D / 'cover.gdshader').write_text('''shader_type canvas_item;
// a picture that fills its card like a poster: cropped around a point, round corners, dark foot for the text
uniform vec2 size = vec2(100.0); uniform vec2 focus = vec2(0.5); uniform float radius = 8.0; uniform float foot = 0.0; uniform float foot_hard = 0.0; uniform float zoom = 1.0; uniform float dim = 1.0; uniform float fade_right = 0.0; uniform float top_only = 0.0;
void fragment() { vec2 ts = 1.0 / TEXTURE_PIXEL_SIZE; float a = size.x / size.y, b = ts.x / ts.y; vec2 k = a > b ? vec2(1.0, b / a) : vec2(a / b, 1.0); if (top_only > 0.5) k = vec2(1.0, size.y / (size.x / b)); vec2 q = (UV - 0.5) / zoom + 0.5; vec2 uv = top_only > 0.5 ? q * k : q * k + (1.0 - k) * focus; vec4 c = texture(TEXTURE, uv); if (uv.y > 1.0) c = vec4(0.102, 0.059, 0.110, 1.0);
	c.rgb *= dim; float y = 1.0 - UV.y; float g = foot > 0.0 ? clamp(1.0 - (y - foot * foot_hard) / max(foot * (1.0 - foot_hard), 0.001), 0.0, 1.0) : 0.0; c.rgb = mix(c.rgb, vec3(0.086, 0.043, 0.094), g * 0.95); vec2 p = abs(UV * size - size * 0.5) - size * 0.5 + radius; float d = length(max(p, vec2(0.0))) - radius; c.a *= clamp(0.5 - d, 0.0, 1.0) * mix(1.0, smoothstep(1.0, 0.55, UV.x), fade_right); COLOR = c; }
''')
(D / 'shade.gdshader').write_text('''shader_type canvas_item;
// dark edges behind the menus, so text stays readable over the live city
uniform vec4 bottom = vec4(0.0); uniform vec4 top = vec4(0.0); uniform vec4 right = vec4(0.0);
float ramp(float t, vec4 r) { return t < r.y ? mix(r.x, r.z, t / max(r.y, 0.001)) : mix(r.z, 0.0, clamp((t - r.y) / max(r.w - r.y, 0.001), 0.0, 1.0)); }
void fragment() { float a = 1.0 - (1.0 - ramp(1.0 - UV.y, bottom)) * (1.0 - ramp(UV.y, top)) * (1.0 - ramp(1.0 - UV.x, right)); COLOR = vec4(0.078, 0.035, 0.086, a); }
''')
(D / 'veil.gdshader').write_text('''shader_type canvas_item;
// darker corners and a trace of film grain, laid over the finished picture
void fragment() { vec2 v = UV - 0.5; float g = fract(sin(dot(UV * vec2(931.3, 677.7) + fract(TIME), vec2(12.9, 78.2))) * 43758.5) * 0.012; COLOR = vec4(vec3(0.0), dot(v, v) * 0.62 + g); }
''')
(D / 'ao.gdshader').write_text('''shader_type spatial;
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
''')
print(len(list(D.glob('*.gdshader'))), 'shaders')
