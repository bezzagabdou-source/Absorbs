shader_type canvas_item;
// darker corners and a trace of film grain, laid over the finished picture
void fragment() { vec2 v = UV - 0.5; float g = fract(sin(dot(UV * vec2(931.3, 677.7) + fract(TIME), vec2(12.9, 78.2))) * 43758.5) * 0.012; COLOR = vec4(vec3(0.0), dot(v, v) * 0.62 + g); }
