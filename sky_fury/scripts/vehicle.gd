extends RigidBody3D
## Original rigid-body car; impacts transfer momentum and can trigger an explosion.

signal exploded(position: Vector3)

var health := 65.0
var exploded_flag := false
var body_mesh: MeshInstance3D


func setup(color_value: Color) -> void:
	collision_layer = 1
	collision_mask = 1 | 2 | 4
	mass = 850.0
	gravity_scale = 1.0
	continuous_cd = RigidBody3D.CCD_MODE_CAST_SHAPE
	var body := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3(2.0,.65,4.1)
	body.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color_value
	mat.metallic = .55
	mat.roughness = .28
	body.material_override = mat
	body.position.y = .65
	add_child(body)
	body_mesh = body
	var cabin := MeshInstance3D.new()
	var cm := BoxMesh.new()
	cm.size = Vector3(1.65,.65,2.0)
	cabin.mesh = cm
	cabin.material_override = mat
	cabin.position = Vector3(0,1.15,.25)
	add_child(cabin)
	for x in [-.92,.92]:
		for z in [-1.25,1.25]:
			var wheel := MeshInstance3D.new()
			var wm := CylinderMesh.new()
			wm.top_radius = .36
			wm.bottom_radius = .36
			wm.height = .20
			wm.radial_segments = 12
			wheel.mesh = wm
			wheel.rotation_degrees.z = 90
			wheel.position = Vector3(x,.38,z)
			add_child(wheel)
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = Vector3(2.0,1.4,4.1)
	collision.shape = shape
	collision.position.y = .7
	add_child(collision)
	add_to_group("vehicles")


func take_damage(amount: float, impulse: Vector3) -> void:
	if exploded_flag:
		return
	apply_central_impulse(impulse * 850.0)
	health -= amount
	if health <= 0.0:
		explode()


func explode() -> void:
	if exploded_flag:
		return
	exploded_flag = true
	exploded.emit(global_position)
	visible = false
	var timer := get_tree().create_timer(1.0)
	timer.timeout.connect(queue_free)
