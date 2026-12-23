class_name Skies extends Node3D
## Sun, sky, air and weather. Writes the numbers every shader reads.
var sun := DirectionalLight3D.new(); var twin := DirectionalLight3D.new(); var env := Environment.new(); var plain := Environment.new(); var mat := ShaderMaterial.new(); var sky := Sky.new(); var dir := Vector3.UP; var wet := 0.0; var rain := 0.0; var night := 0.0; var lamp := 0.0; var exposure := 1.0; var time := 0.0; var _wet := 0.0; var _rain := 0.0; var under := 0.0
static func put(n: StringName, v: Variant) -> void: RenderingServer.global_shader_parameter_set(n, v)
func setup() -> void:
	mat.shader = load("res://shaders/sky.gdshader"); mat.set_shader_parameter("t_noise", Look.noise); sky.sky_material = mat; sky.radiance_size = Sky.RADIANCE_SIZE_128; sky.process_mode = Sky.PROCESS_MODE_QUALITY
	for e in [env, plain]: e.background_mode = Environment.BG_SKY; e.sky = sky; e.ambient_light_source = Environment.AMBIENT_SOURCE_SKY; e.reflected_light_source = Environment.REFLECTION_SOURCE_SKY
	env.tonemap_mode = Environment.TONE_MAPPER_ACES; env.tonemap_white = 6.0; env.adjustment_enabled = true; env.adjustment_saturation = 1.2; env.adjustment_contrast = 1.0; plain.tonemap_mode = Environment.TONE_MAPPER_LINEAR
	# the film curve: shadows a little deeper, lights a little brighter
	var g := Gradient.new(); g.remove_point(1); g.set_color(0, Color.BLACK); for i in range(1, 17): var x := i / 16.0; var y := lerpf(x, x * x * (3 - 2 * x), 0.42); g.add_point(x, Color(y, y, y))
	var t := GradientTexture1D.new(); t.gradient = g; t.width = 256; env.adjustment_color_correction = t
	env.glow_intensity = 0.55; env.glow_strength = 0.9; env.glow_bloom = 0.0; env.glow_hdr_threshold = 1.3; env.glow_hdr_scale = 1.2; env.glow_blend_mode = Environment.GLOW_BLEND_MODE_ADDITIVE
	sun.shadow_enabled = true; sun.shadow_bias = 0.04; sun.shadow_normal_bias = 1.6; sun.shadow_blur = 1.2; sun.directional_shadow_blend_splits = true; sun.layers = 1; add_child(sun); twin.layers = 2; twin.shadow_enabled = false; twin.sky_mode = DirectionalLight3D.SKY_MODE_LIGHT_ONLY; sun.sky_mode = DirectionalLight3D.SKY_MODE_LIGHT_ONLY; add_child(twin)
func quality(q: Dictionary) -> void:
	sun.directional_shadow_mode = [0, DirectionalLight3D.SHADOW_ORTHOGONAL, DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS, 0, DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS][q.splits]; sun.directional_shadow_max_distance = q.shadow_far; sun.directional_shadow_split_1 = 0.2 if q.splits == 2 else 0.1; sun.directional_shadow_split_2 = 0.24; sun.directional_shadow_split_3 = 0.5; sun.directional_shadow_fade_start = 0.85
	RenderingServer.directional_shadow_atlas_set_size(q.shadow, true); RenderingServer.directional_soft_shadow_filter_set_quality(RenderingServer.SHADOW_QUALITY_SOFT_LOW if q.splits > 1 else RenderingServer.SHADOW_QUALITY_SOFT_VERY_LOW); env.glow_enabled = q.bloom
func change(when: String, weather: String, now := false) -> void:
	var p: Dictionary = Data.SKY[when]; var r := weather == "rain"; var el := deg_to_rad(p.el); var az := 0.22 * TAU; dir = Vector3(cos(az) * cos(el), sin(el), sin(az) * cos(el)); var dim := (0.55 if when == "sunset" else 0.3) if r else 1.0; var pic: Texture2D = load("res://sky/%s.webp" % when)
	for l in [sun, twin]: l.basis = Basis.looking_at(-dir); l.light_color = p.sun.linear_to_srgb(); l.light_energy = p.k * dim / PI
	put(&"g_sun_dir", dir); put(&"g_sun_col", Vector3(p.sun.r, p.sun.g, p.sun.b) * p.k * dim); put(&"g_amb", p.amb * (0.86 if r else 1.0)); put(&"g_fog_col", p.fog * (0.82 if r else 1.0)); put(&"g_fog_sun", p.fog_sun * (0.72 if r else 1.0)); put(&"g_fog_k", p.fog_k * (1.6 if r else 1.0)); lamp = p.lamp; night = p.night; put(&"g_lamp", lamp); put(&"g_windows", p.win); put(&"g_night", night); put(&"g_sun_disc", p.disc * (0.12 if r else 1.0)); put(&"g_sky_sat", p.sat * (1.0 if r else 1.12)); put(&"g_sky_gain", p.gain * (0.8 if r else 1.0)); put(&"g_wind", 1.1 if r else 0.5)
	var e: float = p.env * (0.8 if r else 1.0); for i in 9: put(StringName("g_sh%d" % i), Data.SH[when][i] * e)
	exposure = p.exposure; env.tonemap_exposure = exposure * 0.926; mat.set_shader_parameter("t_sky", pic); mat.set_shader_parameter("t_light", load("res://sky/%s_light.hdr" % when)); mat.set_shader_parameter("gain", e); Look.set_sky(pic); _wet = 1.0 if r else 0.0; _rain = _wet
	if now: wet = _wet; rain = _rain
func tick(dt: float) -> void:
	time = fmod(time + dt, 3600.0); wet += (_wet - wet) * minf(1, dt * (0.7 if _wet > 0 else 0.25)); rain += (_rain - rain) * minf(1, dt * 1.2); put(&"g_time", time); put(&"g_wet", wet); put(&"g_rain", rain); put(&"g_under", under)
