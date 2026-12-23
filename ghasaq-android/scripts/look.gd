class_name Look
## Turns the surface description of a model into a material. Equal surfaces share one.
static var noise: Texture2D; static var lamps: Texture2D; static var sky: Texture2D
static var made := {}; static var skied: Array[ShaderMaterial] = []
static func start() -> void:
	noise = load("res://data/noise.png"); lamps = load("res://data/lamps.png")
static func plain(shader: String) -> ShaderMaterial:
	var m := ShaderMaterial.new(); m.shader = load("res://shaders/%s.gdshader" % shader)
	m.set_shader_parameter("t_noise", noise); m.set_shader_parameter("t_lamp", lamps); return m
static func shared(shader: String) -> ShaderMaterial:
	if not made.has(shader): made[shader] = plain(shader)
	return made[shader]
## surfaces that mirror the sky follow it when the time of day changes
static func with_sky(shader: String) -> ShaderMaterial:
	var m := plain(shader); m.set_shader_parameter("t_sky", sky); skied.append(m); return m
static func set_sky(t: Texture2D) -> void:
	sky = t
	for m in skied: m.set_shader_parameter("t_sky", t)
static func tex(id: String) -> Texture2D: return load("res://tex/%s.webp" % id) if id else null
const SIMPLE := {"flat": "flat", "lens": "lens", "glass": "glass", "carglassop": "car_glass_far", "carglass": "car_glass", "head": "car_head", "brake": "car_brake", "signal": "car_signal", "dash": "car_dash", "mirror": "car_mirror", "paint": "car_paint"}
static func shader_of(s: Dictionary) -> String:
	var fam: String = s.fam
	if SIMPLE.has(fam): return SIMPLE[fam]
	match fam:
		"object":
			var matt: bool = s.rough >= 0.5 and s.metal <= 0.4; var on: bool = s.map != ""
			return "object_" + ("m" if on else "") + ("n" if on and s.nor else "") + ("r" if on and s.rm and not matt else "") + ("i" if s.get("inst") else "") + ("t" if matt else "")
		"mask", "lobby": return fam + ("n" if s.nor else "")
		"lights": return "car_lights"
	return fam
static func of(s: Dictionary, tint = null) -> ShaderMaterial:
	var key := "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s" % [s.fam, s.get("map", ""), s.get("nor", ""), s.get("rm", ""), s.get("color", ""), s.get("rough", ""), s.get("metal", ""), s.get("inst", ""), s.get("cell", ""), s.get("tint", "")]
	if tint != null and s.get("inst"): key += "|" + str(tint)
	if made.has(key): return made[key]
	var d := s
	if tint != null and s.get("inst"): d = s.duplicate(); d.inst = 0; d.color = [s.color[0] * tint.r, s.color[1] * tint.g, s.color[2] * tint.b]
	var m := plain(shader_of(d)); made[key] = m
	if d.has("color"): m.set_shader_parameter("tint", Vector3(d.color[0], d.color[1], d.color[2]))
	if d.fam == "tower": m.set_shader_parameter("kind", float(d.get("tint", 0)))
	if d.has("rough"): m.set_shader_parameter("k_rough", d.rough); m.set_shader_parameter("k_metal", d.metal)
	if d.get("map"): m.set_shader_parameter("t_map", tex(d.map))
	if d.get("nor"): m.set_shader_parameter("t_nor", tex(d.nor))
	if d.get("rm"): m.set_shader_parameter("t_rm", tex(d.rm))
	if d.has("small"): m.set_shader_parameter("small", float(d.small))
	if d.has("cell"): m.set_shader_parameter("cell", Vector3(d.cell[0], d.cell[1], d.cell[2])); m.set_shader_parameter("t_windows", tex("sheet_windows"))
	return m
