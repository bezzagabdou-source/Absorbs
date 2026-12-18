extends CharacterBody3D
## Original procedural humanoid fighter: rig, animation, combat, flight and forms.

signal defeated(fighter)
signal health_changed(current: float, maximum: float)
signal transformed(fighter, stage: int)
signal effect_requested(kind: String, position: Vector3, strength: float)
signal attack_landed(attacker, target, damage: float, kind: String)

const PROJECTILE = preload("res://scripts/projectile.gd")

var fighter_data: Dictionary = {}
var fighter_index := 0
var is_player := false
var main
var combat
var opponent
var ai
var skeleton: Skeleton3D
var bone_indices: Dictionary = {}
var body_parts: Dictionary = {}
var materials: Dictionary = {}
var aura_particles: GPUParticles3D
var aura_process: ParticleProcessMaterial
var aura_light: OmniLight3D
var name_label: Label3D
var animation_data: Dictionary = {}
var current_clip := "stance"
var clip_time := 0.0
var hair_sway := 0.0
var cloth_sway := 0.0
var look_ik := true
var foot_ik := true
var hand_ik := true

var max_health := 1000.0
var health := 1000.0
var ki := 100.0
var max_ki := 100.0
var super_meter := 0.0
var form := 0
var form_names: Array = ["Base", "Power-up", "Ultimate", "Final"]
var defeated_flag := false
var action_name := ""
var action_timer := 0.0
var action_duration := 0.0
var hit_at := 0.0
var hit_done := false
var attack_index := -1
var combo_window := 0.0
var combo_count := 0
var queued_actions: Array[String] = []
var external_move := Vector2.ZERO
var ai_fly_request := false
var touch_guard := false
var guard_held := false
var guard_timer := 0.0
var invulnerable := 0.0
var dodge_timer := 0.0
var hitstun := 0.0
var jump_requested := false
var jump_held := false
var boost_held := false
var double_jump := false
var is_flying := false
var flight_time := 0.0
var sonic_cooldown := 0.0
var transform_target := 0
var ultimate_ticks := 0
var rng := RandomNumberGenerator.new()
var arena: Node
var camera_yaw := 0.0
var last_safe_position := Vector3.ZERO


func setup(data: Dictionary, index: int, player_controlled: bool, main_ref, combat_ref) -> void:
	fighter_data = data
	fighter_index = index
	is_player = player_controlled
	main = main_ref
	combat = combat_ref
	name = "Fighter_" + str(data.get("id", index))
	var forms: Array = data.get("forms", [])
	if not forms.is_empty():
		form_names.clear()
		for form_data in forms:
			form_names.append(str(form_data.get("name", "Form")))
	var first_form: Dictionary = forms[0] if not forms.is_empty() else {}
	max_health = float(first_form.get("max_health", 1000))
	health = max_health
	rng.seed = 7100 + index * 131
	_load_animation_data()
	_build_rig()
	_build_collision()
	add_to_group("fighters")


func _load_animation_data() -> void:
	var path := "res://assets/generated/animations.json"
	if FileAccess.file_exists(path):
		var parsed = JSON.parse_string(FileAccess.get_file_as_string(path))
		if parsed is Dictionary:
			animation_data = parsed


func _build_collision() -> void:
	collision_layer = 2
	collision_mask = 1 | 2 | 4
	var shape := CapsuleShape3D.new()
	shape.radius = .38 * float(fighter_data.get("build", 1.0))
	shape.height = 1.85
	var collision := CollisionShape3D.new()
	collision.shape = shape
	collision.position.y = .95
	add_child(collision)
	floor_snap_length = .25
	floor_max_angle = deg_to_rad(60)
	# setup() runs before add_child(); use the spawn transform until then.
	last_safe_position = global_position if is_inside_tree() else position


func _as_color(value, fallback: Color) -> Color:
	if value is Color:
		return value
	if value is Array and value.size() >= 3:
		return Color(float(value[0]), float(value[1]), float(value[2]))
	if value is String:
		return Color.from_string(value, fallback)
	return fallback


func _texture(path: String) -> Texture2D:
	if ResourceLoader.exists(path):
		return load(path) as Texture2D
	return null


func _material(pattern: String, tint: Color) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = tint
	var base := "res://assets/generated/fighters/%s/%s/" % [fighter_data.get("id", "ren"), pattern]
	var albedo := _texture(base + "albedo.png")
	var normal := _texture(base + "normal.png")
	var roughness := _texture(base + "roughness.png")
	var metallic := _texture(base + "metallic.png")
	var ao := _texture(base + "ao.png")
	if albedo:
		mat.albedo_texture = albedo
	if normal:
		mat.normal_enabled = true
		mat.normal_texture = normal
		mat.normal_scale = .65
	if roughness:
		mat.roughness_texture = roughness
	if metallic:
		mat.metallic_texture = metallic
	if ao:
		mat.ao_enabled = true
		mat.ao_texture = ao
	mat.roughness = .72 if pattern != "skin" else .58
	mat.metallic = .08 if pattern == "cloth" else .02
	return mat


func _basic_material(color: Color, emission: float = 0.0) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = .55
	if emission > 0.0:
		mat.emission_enabled = true
		mat.emission = color
		mat.emission_energy_multiplier = emission
	return mat


func _build_rig() -> void:
	skeleton = Skeleton3D.new()
	skeleton.name = "HumanoidRig"
	add_child(skeleton)
	var build := float(fighter_data.get("build", 1.0))
	var bone_defs := [
		["root", "", Vector3.ZERO], ["hips", "root", Vector3(0, .92, 0)],
		["spine", "hips", Vector3(0, .20, 0)], ["chest", "spine", Vector3(0, .28, 0)],
		["neck", "chest", Vector3(0, .25, 0)], ["head", "neck", Vector3(0, .16, 0)],
		["upper_arm.L", "chest", Vector3(-.31 * build, .10, 0)], ["forearm.L", "upper_arm.L", Vector3(0, -.34, 0)], ["hand.L", "forearm.L", Vector3(0, -.31, 0)],
		["upper_arm.R", "chest", Vector3(.31 * build, .10, 0)], ["forearm.R", "upper_arm.R", Vector3(0, -.34, 0)], ["hand.R", "forearm.R", Vector3(0, -.31, 0)],
		["thigh.L", "hips", Vector3(-.17 * build, -.06, 0)], ["shin.L", "thigh.L", Vector3(0, -.40, 0)], ["foot.L", "shin.L", Vector3(0, -.38, 0)],
		["thigh.R", "hips", Vector3(.17 * build, -.06, 0)], ["shin.R", "thigh.R", Vector3(0, -.40, 0)], ["foot.R", "shin.R", Vector3(0, -.38, 0)],
		["hair.01", "head", Vector3(0, .25, .03)], ["hair.02", "hair.01", Vector3(0, .18, .02)],
		["scarf", "neck", Vector3(0, -.02, .12)], ["cape", "chest", Vector3(0, -.05, .18)],
	]
	for def in bone_defs:
		var bone_name: String = def[0]
		var idx := skeleton.add_bone(bone_name)
		bone_indices[bone_name] = idx
		if def[1] != "":
			skeleton.set_bone_parent(idx, bone_indices[def[1]])
		skeleton.set_bone_rest(idx, Transform3D(Basis.IDENTITY, def[2]))
	var cloth_color := _as_color(fighter_data.get("cloth"), Color(.1,.2,.3))
	var skin_color := _as_color(fighter_data.get("skin"), Color(.7,.45,.3))
	var hair_color := _as_color(fighter_data.get("hair"), Color(.1,.1,.15))
	var accent_color := _as_color(fighter_data.get("accent"), Color(1,.4,.1))
	materials.cloth = _material("cloth", cloth_color)
	materials.skin = _material("skin", skin_color)
	materials.hair = _material("hair", hair_color)
	materials.accent = _basic_material(accent_color, .25)
	materials.eyes = _basic_material(Color(.85,.95,1), .5)
	materials.dark = _basic_material(Color(.025,.035,.055))
	# Torso and martial-arts gi.
	_part("hips", _capsule(.23 * build, .34), Vector3(0, .02, 0), materials.cloth)
	_part("spine", _capsule(.25 * build, .48), Vector3(0, .12, 0), materials.cloth)
	_part("chest", _capsule(.28 * build, .52), Vector3(0, .10, 0), materials.cloth)
	_part("chest", _box(Vector3(.48 * build, .10, .30)), Vector3(0, -.10, 0), materials.accent)
	_part("neck", _capsule(.10, .18), Vector3.ZERO, materials.skin)
	_part("head", _sphere(.18, 18, 10), Vector3(0, .17, 0), materials.skin, Vector3(.90, 1.08, .90))
	# Face, glowing eyes and original spiky hair silhouette.
	for side in [-1, 1]:
		_part("head", _sphere(.027, 10, 6), Vector3(side * .065, .19, -.155), materials.eyes)
		_part("head", _box(Vector3(.065, .018, .018)), Vector3(side * .065, .235, -.16), materials.dark)
	for i in range(9):
		var angle := float(i) * TAU / 9.0
		var spike := _cone(.065, .32 + (i % 3) * .055, 7)
		var offset := Vector3(sin(angle) * .13, .32 + cos(angle) * .04, cos(angle) * .11)
		var part := _part("head", spike, offset, materials.hair)
		part.rotation = Vector3(cos(angle) * .65, angle, sin(angle) * .65)
	_part("hair.01", _cone(.09, .40, 8), Vector3(0, .12, .04), materials.hair, Vector3(1, 1, 1), Vector3(-.35, 0, 0))
	_part("hair.02", _cone(.055, .28, 7), Vector3(0, .12, .02), materials.hair, Vector3.ONE, Vector3(-.55, 0, 0))
	# Arms and hands.
	for side in ["L", "R"]:
		_part("upper_arm." + side, _capsule(.105 * build, .36), Vector3(0, -.16, 0), materials.skin)
		_part("forearm." + side, _capsule(.09 * build, .32), Vector3(0, -.15, 0), materials.skin)
		_part("hand." + side, _sphere(.105, 12, 8), Vector3(0, -.06, 0), materials.skin, Vector3(.85, 1.1, .75))
		_part("upper_arm." + side, _capsule(.115 * build, .18), Vector3(0, -.04, 0), materials.cloth)
		# Legs and boots.
		_part("thigh." + side, _capsule(.13 * build, .43), Vector3(0, -.19, 0), materials.cloth)
		_part("shin." + side, _capsule(.105 * build, .38), Vector3(0, -.18, 0), materials.skin)
		_part("foot." + side, _box(Vector3(.20, .13, .34)), Vector3(0, -.04, -.08), materials.dark)
	# Scarf/cape are separate spring-animated cloth meshes.
	_part("scarf", _box(Vector3(.42, .10, .16)), Vector3(0, 0, 0), materials.accent)
	_part("cape", _box(Vector3(.48 * build, .70, .035)), Vector3(0, -.30, .02), materials.cloth)
	# Aura is a real particle system whose intensity follows transformation stage.
	aura_particles = GPUParticles3D.new()
	aura_particles.name = "Aura"
	aura_particles.amount = 48
	aura_particles.lifetime = 1.1
	aura_particles.local_coords = false
	aura_particles.position.y = 1.0
	var pm := ParticleProcessMaterial.new()
	aura_process = pm
	pm.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_SPHERE
	pm.emission_sphere_radius = .65
	pm.direction = Vector3.UP
	pm.spread = 180.0
	pm.gravity = Vector3(0, 2.5, 0)
	pm.initial_velocity_min = .3
	pm.initial_velocity_max = 1.8
	pm.scale_min = .08
	pm.scale_max = .28
	pm.color = _as_color(fighter_data.get("aura"), Color(.2,.8,1))
	aura_particles.process_material = pm
	var aura_mesh := SphereMesh.new()
	aura_mesh.radius = .07
	aura_mesh.height = .14
	aura_mesh.radial_segments = 6
	aura_mesh.rings = 4
	var aura_mat := _basic_material(pm.color, 5.0)
	aura_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	aura_mesh.material = aura_mat
	aura_particles.draw_pass_1 = aura_mesh
	aura_particles.emitting = false
	add_child(aura_particles)
	aura_light = OmniLight3D.new()
	aura_light.light_color = pm.color
	aura_light.light_energy = 0.0
	aura_light.omni_range = 5.0
	aura_light.position.y = 1.1
	add_child(aura_light)
	name_label = Label3D.new()
	name_label.text = str(fighter_data.get("name", "FIGHTER"))
	name_label.font_size = 28
	name_label.outline_size = 5
	name_label.modulate = Color(1, 1, 1, .9)
	name_label.position.y = 2.25
	name_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(name_label)


func _capsule(radius: float, height: float) -> CapsuleMesh:
	var mesh := CapsuleMesh.new()
	mesh.radius = radius
	mesh.height = maxf(height,radius * 2.0 + .001)
	mesh.radial_segments = 12
	mesh.rings = 5
	return mesh


func _sphere(radius: float, segments: int = 16, rings: int = 8) -> SphereMesh:
	var mesh := SphereMesh.new()
	mesh.radius = radius
	mesh.height = radius * 2.0
	mesh.radial_segments = segments
	mesh.rings = rings
	return mesh


func _box(size: Vector3) -> BoxMesh:
	var mesh := BoxMesh.new()
	mesh.size = size
	return mesh


func _cone(radius: float, height: float, segments: int) -> CylinderMesh:
	var mesh := CylinderMesh.new()
	mesh.top_radius = 0.0
	mesh.bottom_radius = radius
	mesh.height = height
	mesh.radial_segments = segments
	return mesh


func _part(bone_name: String, mesh: Mesh, offset: Vector3, mat: Material, scale_value: Vector3 = Vector3.ONE, rotation_value: Vector3 = Vector3.ZERO) -> MeshInstance3D:
	var attachment := BoneAttachment3D.new()
	attachment.bone_name = bone_name
	skeleton.add_child(attachment)
	var instance := MeshInstance3D.new()
	instance.mesh = mesh
	instance.material_override = mat
	instance.position = offset
	instance.scale = scale_value
	instance.rotation = rotation_value
	attachment.add_child(instance)
	body_parts[bone_name + "_" + str(body_parts.size())] = instance
	return instance


func request_action(action: String) -> void:
	## Public input boundary used by keyboard, touch, gamepad and AI.
	if defeated_flag or action.is_empty():
		return
	if action == "release_guard":
		touch_guard = false
		guard_held = false
		return
	if action == "guard":
		touch_guard = true
		guard_held = true
		guard_timer = .18
		return
	# A short buffer makes combo inputs responsive without allowing unbounded queues.
	if queued_actions.size() < 4 and not queued_actions.has(action):
		queued_actions.append(action)


func _update_timers(delta: float) -> void:
	clip_time += delta
	invulnerable = maxf(0.0, invulnerable - delta)
	dodge_timer = maxf(0.0, dodge_timer - delta)
	guard_timer = maxf(0.0, guard_timer - delta)
	combo_window = maxf(0.0, combo_window - delta)
	sonic_cooldown = maxf(0.0, sonic_cooldown - delta)


func _physics_process(delta: float) -> void:
	if fighter_data.is_empty() or defeated_flag:
		return
	_update_timers(delta)
	# AI guards are short reads, while a touch/keyboard guard remains held until release.
	if ai and touch_guard and guard_timer <= 0.0:
		touch_guard = false
		guard_held = false
	if not is_player and ai:
		ai.update(delta)
	elif is_player:
		_read_player_input()
	_process_queued_actions()
	_update_action(delta)
	_update_movement(delta)
	_animate_rig(delta)
	_update_aura(delta)
	if global_position.y < -35.0:
		global_position = last_safe_position + Vector3.UP * 3.0
		velocity = Vector3.ZERO
		receive_hit(80.0, Vector3.UP * 5.0, "fall", opponent)


func _read_player_input() -> void:
	var input := Input.get_vector("move_left", "move_right", "move_forward", "move_back")
	if external_move.length() > .08:
		input = external_move
	external_move = input
	camera_yaw = float(main.get("camera_yaw")) if main and main.get("camera_yaw") != null else 0.0
	guard_held = Input.is_action_pressed("guard") or touch_guard
	jump_held = Input.is_action_pressed("jump_fly")
	boost_held = Input.is_key_pressed(KEY_SHIFT) or Input.is_joy_button_pressed(0, JOY_BUTTON_RIGHT_SHOULDER)
	var action_map := {
		"light": "light_attack", "heavy": "heavy_attack", "ki": "ki_blast",
		"dodge": "dodge", "jump": "jump_fly", "transform": "transform", "special": "special",
	}
	for action in action_map:
		if Input.is_action_just_pressed(action_map[action]):
			request_action(action)
	if Input.is_action_just_pressed("guard"):
		guard_timer = .18


func _process_queued_actions() -> void:
	while not queued_actions.is_empty():
		var action: String = queued_actions.pop_front()
		match action:
			"guard":
				touch_guard = true
				guard_timer = .18
			"release_guard":
				touch_guard = false
			"light", "heavy":
				_start_melee(action)
			"ki":
				_fire_ki("blast")
			"dodge":
				_start_dodge()
			"jump":
				jump_requested = true
			"transform":
				_start_transform()
			"special":
				_start_special()


func _start_melee(kind: String) -> void:
	if action_name in ["transform", "ultimate", "hit", "defeated"] or dodge_timer > 0.0:
		return
	if combo_window <= 0.0:
		attack_index = -1
	attack_index = (attack_index + 1) % 8
	var duration := .24 if kind == "light" else .48
	action_name = kind
	action_duration = duration
	action_timer = duration
	hit_at = duration * .48
	hit_done = false
	combo_window = .55
	current_clip = kind


func _start_dodge() -> void:
	if action_name in ["transform", "ultimate"] or dodge_timer > 0.0:
		return
	dodge_timer = .32
	invulnerable = .28
	action_name = "dodge"
	action_timer = .32
	action_duration = .32
	hit_done = true
	var direction: Vector3 = Vector3.FORWARD
	if external_move.length() > .1:
		direction = Vector3(external_move.x, 0.0, external_move.y).rotated(Vector3.UP, camera_yaw).normalized()
	velocity += direction * 15.0 + Vector3.UP * 2.0
	effect_requested.emit("dodge", global_position, 1.0)


func _start_transform() -> void:
	if form >= 3 or ki < 50.0 or action_name in ["transform", "ultimate", "hit"]:
		return
	ki -= 50.0
	transform_target = form + 1
	action_name = "transform"
	action_duration = 1.35
	action_timer = action_duration
	hit_done = true
	current_clip = "transform"
	effect_requested.emit("transformation_charge", global_position, 1.0 + form)
	if main and main.has_method("on_transformation_started"):
		main.call("on_transformation_started", self)


func _start_special() -> void:
	if action_name in ["transform", "ultimate", "hit"]:
		return
	if super_meter >= 100.0:
		super_meter = 0.0
		action_name = "ultimate"
		action_duration = 1.65
		action_timer = action_duration
		ultimate_ticks = 0
		hit_done = false
		hit_at = .35
		current_clip = "ultimate"
		if main and main.has_method("on_finisher_started"):
			main.call("on_finisher_started", self)
	elif ki >= 75.0:
		_fire_ki("beam")
	elif ki >= 50.0:
		_fire_ki("sphere")


func _fire_ki(kind: String) -> void:
	if action_name in ["transform", "ultimate", "hit"]:
		return
	var cost := 75.0 if kind == "beam" else (50.0 if kind == "sphere" else 25.0)
	if ki < cost or not is_instance_valid(opponent):
		return
	ki -= cost
	var direction: Vector3 = (opponent.global_position - global_position).normalized()
	if direction.length_squared() < .1:
		direction = -global_transform.basis.z
	var projectile = PROJECTILE.new()
	main.add_child(projectile)
	projectile.global_position = global_position + Vector3.UP * 1.25 + direction * .8
	projectile.setup(self, opponent, direction, 48.0 if kind == "sphere" else 30.0, kind, combat)
	action_name = kind
	action_timer = .35
	action_duration = .35
	hit_done = true
	effect_requested.emit("ki_charge", global_position, 1.0)
	if kind == "beam":
		effect_requested.emit("beam", global_position + Vector3.UP * 1.25, 1.5)


func _update_action(delta: float) -> void:
	if action_name == "":
		return
	action_timer -= delta
	if action_name == "transform" and action_timer <= 0.0:
		_apply_transformation()
		return
	if action_name == "ultimate":
		ultimate_ticks += 1
		if action_timer <= .95 and ultimate_ticks % 5 == 0 and is_instance_valid(opponent):
			var direction: Vector3 = (opponent.global_position - global_position).normalized()
			global_position = opponent.global_position - direction * 1.8
			opponent.receive_hit(22.0, direction * 8.0, "ultimate", self)
			effect_requested.emit("ultimate_hit", opponent.global_position, 2.0)
	if not hit_done and action_timer <= action_duration - hit_at:
		hit_done = true
		if action_name in ["light", "heavy"]:
			_resolve_melee()
	if action_timer <= 0.0:
		if action_name in ["light", "heavy"]:
			combo_window = .55
		action_name = ""
		action_timer = 0.0
		if current_clip in ["light", "heavy", "dodge", "transform", "ultimate"]:
			current_clip = "stance"


func _resolve_melee() -> void:
	if not is_instance_valid(opponent) or defeated_flag:
		return
	var to_target: Vector3 = opponent.global_position - global_position
	var distance := to_target.length()
	var range_value := 2.15 if action_name == "light" else 2.65
	if distance > range_value or to_target.normalized().dot(-global_transform.basis.z) < -.05:
		return
	# receive_hit performs the single guard/parry/form resolution for this attack.
	var base_damage := (8.0 + attack_index * 1.6) if action_name == "light" else 24.0
	var impulse := (-global_transform.basis.z) * (5.0 + attack_index * .7) + Vector3.UP * (5.0 if attack_index in [3, 7] else 1.0)
	var result: Dictionary = opponent.receive_hit(base_damage, impulse, action_name, self, form)
	if result.is_empty():
		return
	var actual := float(result.get("actual_damage", 0.0))
	combo_count += 1
	super_meter = minf(100.0, super_meter + 8.0 + maxi(0, attack_index))
	ki = minf(max_ki, ki + float(result.get("ki_gain", 0.0)))
	effect_requested.emit("impact", opponent.global_position + Vector3.UP, 1.0 + maxi(0, attack_index) * .12)
	attack_landed.emit(self, opponent, actual, action_name)
	if main and main.has_method("on_attack_landed"):
		main.call("on_attack_landed", self, opponent, actual, action_name)


func receive_hit(damage: float, impulse: Vector3, kind: String, source, damage_form: int = -1) -> Dictionary:
	if defeated_flag or damage <= 0.0 or invulnerable > 0.0:
		return {}
	var hit_form := damage_form
	if hit_form < 0:
		hit_form = int(source.form) if source != null and source.get("form") != null else 0
	var result: Dictionary = combat.resolve_hit(damage, guard_held or touch_guard, guard_timer > 0.0, dodge_timer > 0.0, hit_form)
	var actual: float = float(result.damage)
	result["actual_damage"] = actual
	health = maxf(0.0, health - actual)
	ki = minf(max_ki, ki + float(result.ki_gain) * .35)
	super_meter = minf(100.0, super_meter + actual * .18)
	velocity += impulse
	if actual > 0.0:
		action_name = "hit"
		action_timer = float(result.stun)
		action_duration = action_timer
		hit_done = true
		hitstun = action_timer
		current_clip = "hit"
		if kind == "heavy" or kind == "ultimate" or kind == "sphere":
			is_flying = true
			velocity.y = maxf(velocity.y, 5.0)
		invulnerable = .08
	health_changed.emit(health, max_health)
	if actual > 0.0:
		effect_requested.emit("hit", global_position + Vector3.UP, clampf(actual / 25.0, .3, 3.0))
		if main and main.has_method("on_fighter_hit"):
			main.call("on_fighter_hit", self, source, actual, kind)
	else:
		effect_requested.emit("dodge", global_position, .5)
	if bool(result.counter) and is_instance_valid(source) and source != self:
		source.velocity += (source.global_position - global_position).normalized() * 4.0
		if main and main.has_method("on_counter"):
			main.call("on_counter", self, source)
	if health <= 0.0:
		_die(source)
	return result


func _die(source) -> void:
	if defeated_flag:
		return
	defeated_flag = true
	action_name = "defeated"
	action_timer = 999.0
	current_clip = "defeated"
	is_flying = true
	velocity += Vector3.UP * 8.0
	effect_requested.emit("defeat", global_position, 3.0)
	defeated.emit(self)


func _apply_transformation() -> void:
	form = clampi(transform_target, 0, 3)
	var forms: Array = fighter_data.get("forms", [])
	if form < forms.size():
		max_health = float(forms[form].get("max_health", max_health))
		health = minf(max_health, health + max_health * .28)
		max_ki = 100.0 + form * 20.0
		ki = max_ki
	action_name = ""
	action_timer = 0.0
	current_clip = "stance"
	effect_requested.emit("transformation", global_position, 2.0 + form)
	transformed.emit(self, form)
	health_changed.emit(health, max_health)


func _update_movement(delta: float) -> void:
	var input := external_move
	if is_player and not ai:
		input = Input.get_vector("move_left", "move_right", "move_forward", "move_back")
		if external_move.length() > .08:
			input = external_move
	if input.length() > 1.0:
		input = input.normalized()
	var move_direction := Vector3(input.x, 0, input.y).rotated(Vector3.UP, camera_yaw)
	var speed := 7.0 * (1.0 + form * .13) * float(fighter_data.get("forms", [{"speed":1}])[mini(form, 3)].get("speed", 1.0))
	if action_name in ["light", "heavy", "transform", "ultimate", "hit"]:
		speed *= .22
	if is_flying:
		flight_time += delta
		var stepped_flight: Vector3 = combat.flight_step(velocity, input, delta, boost_held)
		velocity.x = stepped_flight.x
		velocity.z = stepped_flight.z
		var vertical := 0.0
		if jump_held or ai_fly_request:
			vertical = 11.0
		elif ai and is_instance_valid(opponent):
			# Follow the opponent's altitude instead of hovering above a grounded target.
			vertical = clampf((opponent.global_position.y - global_position.y) * 2.0, -6.0, 11.0)
		elif input.y < -.1:
			vertical = 5.0
		elif input.y > .1:
			vertical = -6.0
		else:
			vertical = sin(flight_time * 3.0) * .7
		velocity.y = move_toward(velocity.y, vertical, delta * 20.0)
		if velocity.length() > 34.0 and sonic_cooldown <= 0.0:
			sonic_cooldown = 1.4
			effect_requested.emit("sonic_boom", global_position, velocity.length() / 35.0)
	else:
		velocity.x = move_toward(velocity.x, move_direction.x * speed, delta * 42.0)
		velocity.z = move_toward(velocity.z, move_direction.z * speed, delta * 42.0)
		if not is_on_floor():
			velocity.y -= float(ProjectSettings.get_setting("physics/3d/default_gravity", 18.0)) * delta
		if jump_requested:
			jump_requested = false
			if is_on_floor():
				velocity.y = 9.0
				double_jump = false
				effect_requested.emit("takeoff", global_position, 1.0)
			elif not double_jump:
				velocity.y = 8.5
				double_jump = true
				effect_requested.emit("double_jump", global_position, 1.0)
			else:
				is_flying = true
				effect_requested.emit("takeoff", global_position, 1.5)
		if is_on_floor() and absf(velocity.y) < .2 and not is_flying:
			double_jump = false
	if ai_fly_request and not is_flying and not is_on_floor():
		is_flying = true
		ai_fly_request = false
	if is_flying and is_on_floor() and velocity.y <= 0.0 and not jump_held:
		is_flying = false
	move_and_slide()
	global_position.x = clampf(global_position.x, -585.0, 585.0)
	global_position.z = clampf(global_position.z, -585.0, 585.0)
	if is_on_floor() and action_name != "hit":
		last_safe_position = global_position
	# Face the opponent while fighting, otherwise face travel direction.
	if is_instance_valid(opponent) and not defeated_flag:
		var look: Vector3 = opponent.global_position - global_position
		look.y = 0
		if look.length() > .1:
			global_transform.basis = Basis.looking_at(look.normalized(), Vector3.UP)
	elif move_direction.length() > .1:
		global_transform.basis = Basis.looking_at(move_direction.normalized(), Vector3.UP)


func _animate_rig(delta: float) -> void:
	if not skeleton:
		return
	for bone_name in bone_indices:
		skeleton.set_bone_pose_rotation(bone_indices[bone_name], Quaternion.IDENTITY)
	var t := clip_time
	var speed := velocity.length()
	var run_weight := clampf(speed / 7.0, 0.0, 1.0)
	var breathe := sin(t * 2.2) * .025
	_rot("spine", breathe + run_weight * .08, 0, 0)
	_rot("chest", -breathe * .6, sin(t * 1.3) * .025, 0)
	_rot("head", sin(t * 1.7) * .025, sin(t * .9) * .06, 0)
	if current_clip == "run" or (speed > .5 and action_name == ""):
		var phase := t * (5.0 + speed * .45)
		_rot("thigh.L", sin(phase) * .65 * run_weight, 0, 0)
		_rot("thigh.R", -sin(phase) * .65 * run_weight, 0, 0)
		_rot("shin.L", maxf(0, -sin(phase)) * .65 * run_weight, 0, 0)
		_rot("shin.R", maxf(0, sin(phase)) * .65 * run_weight, 0, 0)
		_rot("upper_arm.L", -sin(phase) * .45 * run_weight, 0, 0)
		_rot("upper_arm.R", sin(phase) * .45 * run_weight, 0, 0)
	if is_flying:
		_rot("thigh.L", .35 + sin(t * 3) * .08, 0, -.12)
		_rot("thigh.R", .35 - sin(t * 3) * .08, 0, .12)
		_rot("upper_arm.L", -.35, 0, -.55)
		_rot("upper_arm.R", -.35, 0, .55)
		_rot("cape", .35 + sin(t * 5) * .12, 0, 0)
	if guard_held or touch_guard or current_clip == "guard":
		_rot("upper_arm.L", -1.0, 0, -.35)
		_rot("upper_arm.R", -1.0, 0, .35)
		_rot("forearm.L", -.85, 0, 0)
		_rot("forearm.R", -.85, 0, 0)
	if action_name in ["light", "heavy"]:
		var progress := 1.0 - action_timer / maxf(action_duration, .01)
		var swing := sin(progress * PI) * (1.2 if action_name == "light" else 1.8)
		var side := 1.0 if attack_index % 2 == 0 else -1.0
		_rot("upper_arm.R" if side > 0 else "upper_arm.L", -swing * side, 0, .25 * side)
		_rot("forearm.R" if side > 0 else "forearm.L", -.5 * swing, 0, 0)
		_rot("chest", 0, swing * .25 * side, 0)
	if action_name == "hit":
		_rot("spine", -.35, 0, .12)
		_rot("head", .25, 0, 0)
	if action_name == "transform":
		_rot("upper_arm.L", -1.4, 0, -.5)
		_rot("upper_arm.R", -1.4, 0, .5)
		_rot("head", -.25, 0, 0)
	if action_name == "ultimate":
		_rot("upper_arm.R", -1.8 + sin(t * 18) * .4, 0, .3)
		_rot("upper_arm.L", -1.8 - sin(t * 18) * .4, 0, -.3)
	if current_clip == "victory":
		_rot("upper_arm.R", -2.4, 0, .2)
		_rot("head", -.15, 0, 0)
	# Spring-bone secondary motion for hair and cloth.
	hair_sway = lerpf(hair_sway, clampf(-velocity.z * .018, -.35, .35), delta * 7.0)
	cloth_sway = lerpf(cloth_sway, clampf(velocity.length() * .025, 0, .65), delta * 5.0)
	_rot("hair.01", hair_sway + sin(t * 4) * .035, 0, sin(t * 3) * .04)
	_rot("hair.02", hair_sway * 1.4, 0, cos(t * 4) * .06)
	_rot("scarf", cloth_sway + sin(t * 5) * .08, 0, 0)
	_rot("cape", cloth_sway + sin(t * 4) * .06, 0, 0)
	if foot_ik and is_on_floor() and speed > .2:
		_solve_foot_ik("L", sin(t * 8) * .12)
		_solve_foot_ik("R", -sin(t * 8) * .12)
	if look_ik and is_instance_valid(opponent) and action_name not in ["hit", "transform"]:
		_solve_look_at()
	if hand_ik and (guard_held or touch_guard):
		_solve_hand_ik()


func _rot(bone_name: String, x: float, y: float, z: float) -> void:
	if not bone_indices.has(bone_name):
		return
	var q := Basis.from_euler(Vector3(x, y, z)).get_rotation_quaternion()
	skeleton.set_bone_pose_rotation(bone_indices[bone_name], q)


func _solve_foot_ik(side: String, stride: float) -> void:
	# Analytic two-bone approximation in the sagittal plane; terrain height is sampled by the arena.
	var thigh_name := "thigh." + side
	var shin_name := "shin." + side
	if not bone_indices.has(thigh_name) or not bone_indices.has(shin_name):
		return
	var upper := .40
	var lower := .38
	var target_drop := upper + lower - absf(stride) * .35
	var extension := clampf((target_drop - .25) / (upper + lower), .25, 1.0)
	var hip_angle := acos(clampf(extension, -1.0, 1.0)) * .55 + stride
	var knee_angle := PI - acos(clampf((upper * upper + lower * lower - target_drop * target_drop) / (2 * upper * lower), -1.0, 1.0))
	_rot(thigh_name, hip_angle, 0, 0)
	_rot(shin_name, -knee_angle * .55, 0, 0)


func _solve_look_at() -> void:
	if not bone_indices.has("head"):
		return
	var head_pose := skeleton.get_bone_global_pose(bone_indices["head"])
	var direction: Vector3 = (opponent.global_position + Vector3.UP * 1.5 - head_pose.origin).normalized()
	var local: Vector3 = skeleton.global_transform.basis.inverse() * direction
	if local.length_squared() > .01:
		var target_basis: Basis = Basis.looking_at(local.normalized(), Vector3.UP)
		var q: Quaternion = target_basis.get_rotation_quaternion()
		skeleton.set_bone_pose_rotation(bone_indices["head"], q.slerp(Quaternion.IDENTITY, .72))


func _solve_hand_ik() -> void:
	# Bring both hands toward a guard target in front of the chest.
	for side in ["L", "R"]:
		var upper: String = "upper_arm." + str(side)
		var fore: String = "forearm." + str(side)
		if bone_indices.has(upper):
			_rot(upper, -1.1, 0, -.25 if side == "L" else .25)
		if bone_indices.has(fore):
			_rot(fore, -.9, 0, 0)


func _update_aura(delta: float) -> void:
	if not aura_particles:
		return
	var aura_color := _as_color(fighter_data.get("aura"), Color(.2,.8,1))
	if form > 0:
		var forms: Array = fighter_data.get("forms", [])
		if form < forms.size():
			aura_color = _as_color(forms[form].get("aura"), aura_color)
			if forms[form].has("hair"):
				materials.hair.albedo_color = _as_color(forms[form].get("hair"), materials.hair.albedo_color)
				materials.hair.emission_enabled = true
				materials.hair.emission = aura_color
				materials.hair.emission_energy_multiplier = .35 + form * .25
			if forms[form].has("eyes"):
				materials.eyes.albedo_color = _as_color(forms[form].get("eyes"), materials.eyes.albedo_color)
				materials.eyes.emission = materials.eyes.albedo_color
				materials.eyes.emission_energy_multiplier = 2.0 + form
	aura_particles.emitting = form > 0 or action_name == "transform"
	aura_process.color = aura_color
	aura_light.light_color = aura_color
	aura_light.light_energy = lerpf(aura_light.light_energy, float(form) * 1.2 + (1.5 if action_name == "transform" else 0.0), delta * 5.0)
	var target_scale := 1.0 + form * .025
	skeleton.scale = skeleton.scale.lerp(Vector3.ONE * target_scale, delta * 4.0)
	if name_label:
		name_label.text = str(fighter_data.get("name", "FIGHTER")) + "  ·  " + form_names[form]
