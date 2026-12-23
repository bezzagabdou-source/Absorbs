shader_type spatial;
render_mode cull_back;
#include "common.gdshaderinc"
varying float y; varying vec4 on;
void vertex() { y = VERTEX.y; on = INSTANCE_CUSTOM; wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; }
void fragment() { float r = step(6.82, y), g = step(y, 6.53), a = 1.0 - r - g; ALBEDO = vec3(0.0015); ROUGHNESS = 0.35; EMISSION = (vec3(1.0, 0.03, 0.01) * r * on.x + vec3(1.0, 0.42, 0.02) * a * on.y + vec3(0.03, 1.0, 0.42) * g * on.z) * 3.2 + 0.004; FOG = air(wp, CAMERA_POSITION_WORLD); }
