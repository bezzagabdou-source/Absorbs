extends Node3D
## Bounded mobile VFX and rigid-body debris pool.

var combat
var quality := 1
var debris: Array = []
var effects: Array = []
var max_debris := 70
var max_effects := 36
var rng := RandomNumberGenerator.new()


func setup(combat_ref, quality_level: int) -> void:
	combat = combat_ref
	quality = quality_level
	max_debris = [28,55,90][quality]
	max_effects = [18,28,42][quality]
	rng.seed = 0xF17


func _ready() -> void:
	rng.seed = 0xF17


func _trim_effects() -> void:
	while effects.size() > max_effects:
		var old = effects.pop_front()
		if is_instance_valid(old):
			old.queue_free()


func _particles(position_value: Vector3, color_value: Color, amount: int, speed: float, lifetime: float, size_value: float = .18) -> GPUParticles3D:
	var particles := GPUParticles3D.new()
	particles.amount = maxi(4,amount)
	particles.lifetime = lifetime
	particles.one_shot = true
	particles.explosiveness = .92
	particles.local_coords = false
	particles.position = position_value
	var pm := ParticleProcessMaterial.new()
	pm.direction = Vector3.UP
	pm.spread = 180.0
	pm.gravity = Vector3(0,-4,0)
	pm.initial_velocity_min = speed * .35
	pm.initial_velocity_max = speed
	pm.scale_min = size_value * .4
	pm.scale_max = size_value
	pm.color = color_value
	particles.process_material = pm
	var mesh := SphereMesh.new()
	mesh.radius = size_value
	mesh.height = size_value * 2
	mesh.radial_segments = 6
	mesh.rings = 4
	var mat := StandardMaterial3D.new()
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.albedo_color = color_value
	mat.emission_enabled = true
	mat.emission = color_value
	mat.emission_energy_multiplier = 2.5
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mesh.material = mat
	particles.draw_pass_1 = mesh
	add_child(particles)
	particles.emitting = true
	effects.append(particles)
	var timer := get_tree().create_timer(lifetime + .5)
	timer.timeout.connect(_remove_effect.bind(particles))
	_trim_effects()
	return particles


func _ring(position_value: Vector3, color_value: Color, max_scale: float = 7.0, vertical: bool = false) -> void:
	var ring := MeshInstance3D.new()
	var torus := TorusMesh.new()
	torus.inner_radius = .75
	torus.outer_radius = 1.0
	torus.rings = 24
	torus.ring_segments = 6
	ring.mesh = torus
	var mat := StandardMaterial3D.new()
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.albedo_color = color_value
	mat.emission_enabled = true
	mat.emission = color_value
	mat.emission_energy_multiplier = 3.0
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	ring.material_override = mat
	ring.position = position_value
	if not vertical:
		ring.rotation_degrees.x = 90
	add_child(ring)
	effects.append(ring)
	_trim_effects()
	var tween := create_tween().bind_node(ring)
	tween.tween_property(ring,"scale",Vector3.ONE * max_scale,.38).set_trans(Tween.TRANS_QUAD).set_ease(Tween.EASE_OUT)
	tween.parallel().tween_method(_fade_material.bind(mat),0.0,1.0,.38)
	tween.tween_callback(_remove_effect.bind(ring))


func _remove_effect(node) -> void:
	effects.erase(node)
	if is_instance_valid(node):
		node.queue_free()


func _fade_material(value: float, mat: StandardMaterial3D) -> void:
	var color_value := mat.albedo_color
	color_value.a = 1.0 - value
	mat.albedo_color = color_value


func impact(position_value: Vector3, strength: float, kind: String = "hit") -> void:
	var color_value := Color(.35,.85,1.0) if kind in ["ki","beam","blast"] else Color(1.0,.48,.12)
	_particles(position_value,color_value,int(8 + strength * 8),5.0 + strength * 4.0,.48,.10 + strength * .035)
	_ring(position_value,color_value,3.0 + strength * 2.0)
	if strength > 1.5:
		_particles(position_value + Vector3.UP * .3,Color(.30,.25,.20),int(8 * strength),3.0,.9,.28)


func explosion(position_value: Vector3, strength: float = 2.0) -> void:
	_particles(position_value,Color(1.0,.28,.04),int(30 * strength),12.0 * strength,1.1,.25)
	_particles(position_value + Vector3.UP * 2,Color(.16,.14,.13),int(18 * strength),4.0,2.2,.55)
	_ring(position_value,Color(1.0,.45,.08),10.0 * strength)
	var light := OmniLight3D.new()
	light.position = position_value + Vector3.UP * 2
	light.light_color = Color(1.0,.32,.06)
	light.light_energy = 5.0 * strength
	light.omni_range = 18.0 * strength
	add_child(light)
	effects.append(light)
	_trim_effects()
	var timer := get_tree().create_timer(.22)
	timer.timeout.connect(_remove_effect.bind(light))


func transformation(position_value: Vector3, stage: int) -> void:
	var color_value := Color(.25,.75,1.0).lerp(Color(1.0,.35,.08),float(stage) / 3.0)
	_particles(position_value + Vector3.UP, color_value, 35 + stage * 12, 7.0 + stage, 1.5, .16)
	_ring(position_value,color_value,10.0 + stage * 2.0)
	_ring(position_value + Vector3.UP * 2,color_value,7.0 + stage * 2.0,true)


func sonic_boom(position_value: Vector3, strength: float) -> void:
	_ring(position_value,Color(.65,.85,1.0),5.0 + strength * 4.0,true)
	_particles(position_value,Color(.65,.85,1.0),18,10.0,.55,.08)


func spawn_debris(center: Vector3, size_value: Vector3, count: int, material_name: String = "concrete", impulse: Vector3 = Vector3.ZERO) -> void:
	if not combat:
		return
	var chunks: Array = combat.fracture_chunks(center,size_value,count,rng.randi())
	for chunk in chunks:
		if debris.size() >= max_debris:
			var old = debris.pop_front()
			if is_instance_valid(old):
				old.queue_free()
		var body := RigidBody3D.new()
		body.collision_layer = 4
		body.collision_mask = 1 | 2 | 4
		body.mass = 4.0
		body.position = chunk.position
		body.linear_velocity = chunk.velocity + impulse
		body.angular_velocity = chunk.angular
		body.continuous_cd = RigidBody3D.CCD_MODE_CAST_RAY
		var mesh_instance := MeshInstance3D.new()
		var mesh := BoxMesh.new()
		mesh.size = chunk.size
		mesh_instance.mesh = mesh
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(.32,.34,.36) if material_name == "concrete" else Color(.12,.28,.38)
		mat.roughness = .85
		if ResourceLoader.exists("res://assets/generated/terrain/%s/albedo.png" % material_name):
			mat.albedo_texture = load("res://assets/generated/terrain/%s/albedo.png" % material_name)
		mesh_instance.material_override = mat
		body.add_child(mesh_instance)
		var collision := CollisionShape3D.new()
		var shape := BoxShape3D.new()
		shape.size = chunk.size
		collision.shape = shape
		body.add_child(collision)
		body.set_meta("born",Time.get_ticks_msec())
		add_child(body)
		debris.append(body)


func _process(_delta: float) -> void:
	for i in range(debris.size() - 1,-1,-1):
		var body = debris[i]
		if not is_instance_valid(body):
			debris.remove_at(i)
			continue
		var age := (Time.get_ticks_msec() - int(body.get_meta("born",0))) / 1000.0
		if age > 6.0 and body.linear_velocity.length() < .6:
			body.sleeping = true
		if age > 24.0:
			body.queue_free()
			debris.remove_at(i)
