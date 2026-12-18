extends StaticBody3D
## Fracturable city building with original procedural facade details.

signal fractured(center: Vector3, size: Vector3, material_name: String)

var building_size := Vector3(16, 20, 16)
var health := 180.0
var material_name := "concrete"
var visual_root: Node3D
var collision: CollisionShape3D
var destroyed := false
var rng := RandomNumberGenerator.new()


func setup(size_value: Vector3, material: String, seed_value: int) -> void:
	building_size = size_value
	material_name = material
	health = 120.0 + building_size.y * 7.0
	rng.seed = seed_value
	_build()


func _build() -> void:
	visual_root = Node3D.new()
	add_child(visual_root)
	var body_mesh := BoxMesh.new()
	body_mesh.size = building_size
	var body := MeshInstance3D.new()
	body.mesh = body_mesh
	body.material_override = _material(material_name, Color(.42,.46,.50) if material_name == "concrete" else Color(.12,.25,.34))
	visual_root.add_child(body)
	collision = CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = building_size
	collision.shape = shape
	add_child(collision)
	# Window grids, balconies, AC units and original signs are geometry, not decals.
	var window_mat := _material("glass", Color(.10,.32,.48))
	window_mat.emission_enabled = true
	window_mat.emission = Color(.08,.20,.32)
	window_mat.emission_energy_multiplier = .35
	var rows := maxi(2, int(building_size.y / 3.2))
	var cols := maxi(2, int(building_size.x / 3.0))
	for row in range(rows):
		for col in range(cols):
			if rng.randf() < .18:
				continue
			var window := MeshInstance3D.new()
			var wm := BoxMesh.new()
			wm.size = Vector3(1.25, 1.45, .10)
			window.mesh = wm
			window.material_override = window_mat
			window.position = Vector3(-building_size.x * .5 + 1.6 + col * (building_size.x - 3.2) / maxf(1, cols - 1), -building_size.y * .5 + 2.0 + row * 3.0, -building_size.z * .5 - .06)
			visual_root.add_child(window)
		if row % 2 == 0:
			var balcony := MeshInstance3D.new()
			var bm := BoxMesh.new()
			bm.size = Vector3(building_size.x * .72, .14, 1.0)
			balcony.mesh = bm
			balcony.material_override = _material("metal", Color(.25,.28,.30))
			balcony.position = Vector3(0, -building_size.y * .5 + 2.0 + row * 3.0 - 1.0, -building_size.z * .5 - .55)
			visual_root.add_child(balcony)
	for i in range(3):
		var ac := MeshInstance3D.new()
		var am := BoxMesh.new()
		am.size = Vector3(1.2,.8,.8)
		ac.mesh = am
		ac.material_override = _material("metal", Color(.35,.38,.40))
		ac.position = Vector3(rng.randf_range(-building_size.x*.35,building_size.x*.35), building_size.y*.5 + .45, rng.randf_range(-building_size.z*.3,building_size.z*.3))
		visual_root.add_child(ac)
	var sign := Label3D.new()
	sign.text = "SKY DISTRICT  •  ORIGINAL ARENA"
	sign.font_size = 24
	sign.outline_size = 4
	sign.modulate = Color(.9,.75,.35)
	sign.position = Vector3(0, building_size.y * .5 - 1.0, -building_size.z * .5 - .15)
	sign.rotation_degrees.y = 180
	visual_root.add_child(sign)


func _material(pattern: String, tint: Color) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = tint
	mat.roughness = .68 if pattern != "metal" else .32
	mat.metallic = .35 if pattern == "metal" else .05
	var path := "res://assets/generated/terrain/%s/" % pattern
	if ResourceLoader.exists(path + "albedo.png"):
		mat.albedo_texture = load(path + "albedo.png")
	if ResourceLoader.exists(path + "normal.png"):
		mat.normal_enabled = true
		mat.normal_texture = load(path + "normal.png")
	return mat


func take_damage(amount: float, impulse: Vector3 = Vector3.ZERO) -> void:
	if destroyed:
		return
	health -= amount
	if health <= 0.0:
		fracture()


func fracture() -> void:
	if destroyed:
		return
	destroyed = true
	collision.set_deferred("disabled", true)
	visual_root.visible = false
	fractured.emit(global_position, building_size, material_name)
	var timer := get_tree().create_timer(2.0)
	timer.timeout.connect(queue_free)
