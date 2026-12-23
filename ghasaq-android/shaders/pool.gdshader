shader_type spatial;
render_mode unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled, blend_add;
#include "common.gdshaderinc"
varying vec4 col; varying vec2 q;
void vertex() { q = vec2(VERTEX.x, VERTEX.y * 0.5 + 0.5); col = INSTANCE_CUSTOM; float a = MODEL_MATRIX[0].x, c = cos(a), s = sin(a), lx = VERTEX.x * col.w, lz = (VERTEX.y + 1.0) * col.w * 1.5; vec3 o = MODEL_MATRIX[3].xyz; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(o.x + lx * c + lz * s, o.y, o.z - lx * s + lz * c, 1.0); POSITION.z += 0.00004 * POSITION.w; }
void fragment() { float x = abs(q.x), y = q.y; ALBEDO = col.rgb; ALPHA = smoothstep(y * 0.8 + 0.24, 0.0, x) * smoothstep(0.0, 0.12, y) * smoothstep(1.0, 0.15, y) * 0.5; }
