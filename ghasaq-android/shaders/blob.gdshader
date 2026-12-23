shader_type spatial;
render_mode unshaded, depth_draw_never, cull_disabled, fog_disabled, shadows_disabled;
#include "common.gdshaderinc"
varying vec4 col; varying vec2 q;
void vertex() { q = VERTEX.xy; col = INSTANCE_CUSTOM; float a = MODEL_MATRIX[0].x, c = cos(a), s = sin(a), lx = VERTEX.x * col.x, lz = VERTEX.y * col.y; vec3 o = MODEL_MATRIX[3].xyz; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(o.x + lx * c + lz * s, o.y, o.z - lx * s + lz * c, 1.0); POSITION.z += 0.00004 * POSITION.w; }
void fragment() { float pad = min(col.x * 0.45, 0.6); vec2 e = abs(q) * col.xy - (col.xy - pad); float sd = length(max(e, vec2(0.0))) + min(max(e.x, e.y), 0.0), k = clamp((pad - sd) / (pad * 1.5), 0.0, 1.0); ALBEDO = vec3(0.0); ALPHA = k * k * (3.0 - k * 2.0) * col.z; }
