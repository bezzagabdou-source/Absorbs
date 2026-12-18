extends Node3D
## Original ki projectile / continuous beam simulation.

var owner_fighter
var target_fighter
var velocity := Vector3.ZERO
var damage := 30.0
var kind := "blast"
var lifetime := 3.0
var age := 0.0
var radius := .45
var hit_cooldown := 0.0
var mesh_instance: MeshInstance3D
var trail: GPUParticles3D
var core


func setup(source, target, direction: Vector3, power: float, projectile_kind: String, combat) -> void:
	owner_fighter = source
	target_fighter = target
	velocity = direction.normalized() * (42.0 if projectile_kind == "beam" else 32.0)
	damage = power
	kind = projectile_kind
	core = combat
	if direction.length_squared() > .001:
		global_transform.basis = Basis.looking_at(direction.normalized(), Vector3.UP)
	radius = 1.5 if kind == "sphere" else (.32 if kind == "beam" else .48)
	lifetime = 1.8 if kind == "beam" else (4.0 if kind == "sphere" else 3.0)
	_build_visual()


func _build_visual() -> void:
	mesh_instance = MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = radius
	sphere.height = radius * 2.0
	sphere.radial_segments = 16 if kind != "sphere" else 32
	sphere.rings = 8 if kind != "sphere" else 16
	mesh_instance.mesh = sphere
	var mat := StandardMaterial3D.new()
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.albedo_color = Color(0.25, 0.85, 1.0, .85) if kind != "sphere" else Color(1.0, .55, .12, .8)
	mat.emission_enabled = true
	mat.emission = mat.albedo_color
	mat.emission_energy_multiplier = 4.0
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mesh_instance.material_override = mat
	add_child(mesh_instance)
	if kind == "beam":
		var cylinder := CylinderMesh.new()
		cylinder.top_radius = radius * .45
		cylinder.bottom_radius = radius * .45
		cylinder.height = 18.0
		cylinder.radial_segments = 12
		mesh_instance.mesh = cylinder
		mesh_instance.rotation_degrees.x = 90
		mesh_instance.position.z = -9.0
		mesh_instance.material_override = mat
	trail = GPUParticles3D.new()
	trail.amount = 32 if kind != "sphere" else 80
	trail.lifetime = .65
	trail.local_coords = false
	var process_material := ParticleProcessMaterial.new()
	process_material.direction = Vector3(0, 0, 1)
	process_material.spread = 25.0
	process_material.initial_velocity_min = 1.0
	process_material.initial_velocity_max = 5.0
	process_material.scale_min = .15
	process_material.scale_max = .65 if kind == "sphere" else .35
	process_material.color = mat.albedo_color
	trail.process_material = process_material
	var particle_mesh := SphereMesh.new()
	particle_mesh.radius = .12
	particle_mesh.height = .24
	particle_mesh.radial_segments = 6
	particle_mesh.rings = 3
	var particle_mat := StandardMaterial3D.new()
	particle_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	particle_mat.albedo_color = mat.albedo_color
	particle_mat.emission_enabled = true
	particle_mat.emission = mat.albedo_color
	particle_mesh.material = particle_mat
	trail.draw_pass_1 = particle_mesh
	add_child(trail)
	trail.emitting = true


func _physics_process(delta: float) -> void:
	age += delta
	hit_cooldown = maxf(0.0, hit_cooldown - delta)
	if age >= lifetime or not is_instance_valid(target_fighter):
		queue_free()
		return
	if kind == "beam":
		# The beam is a short continuous collision volume, not just a visual line.
		if hit_cooldown <= 0.0 and is_instance_valid(target_fighter):
			var beam_end := global_position - global_transform.basis.z * 22.0
			if core.segment_sphere_hit(global_position, beam_end, target_fighter.global_position + Vector3.UP, 1.0 + radius):
				var to_target: Vector3 = target_fighter.global_position - global_position
				target_fighter.receive_hit(damage * .16, -to_target.normalized() * 2.0, "beam", owner_fighter)
				hit_cooldown = .14
		return
	var old_position := global_position
	var step: Dictionary = core.integrate_projectile(global_position, velocity, delta, 2.5 if kind == "sphere" else .4)
	global_position = step.position
	velocity = step.velocity
	if kind == "sphere":
		mesh_instance.scale = Vector3.ONE * (1.0 + sin(age * 8.0) * .08)
	if is_instance_valid(target_fighter) and core.segment_sphere_hit(old_position, global_position, target_fighter.global_position + Vector3.UP, 1.0 + radius):
		target_fighter.receive_hit(damage, velocity.normalized() * (12.0 if kind == "sphere" else 7.0), kind, owner_fighter)
		queue_free()
		return
	if global_position.y < -18.0 or absf(global_position.x) > 650.0 or absf(global_position.z) > 650.0:
		queue_free()
