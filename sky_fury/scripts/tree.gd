extends StaticBody3D
## Wind-animated tree with LOD and a snapping trunk state.

signal snapped(position: Vector3)

var health := 45.0
var snapped_flag := false
var foliage: Node3D
var trunk: MeshInstance3D
var leaf_material: ShaderMaterial


func setup(height_value: float, seed_value: int) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = seed_value
	var trunk_mesh := CylinderMesh.new()
	trunk_mesh.top_radius = .16
	trunk_mesh.bottom_radius = .30
	trunk_mesh.height = height_value
	trunk_mesh.radial_segments = 8
	trunk = MeshInstance3D.new()
	trunk.mesh = trunk_mesh
	var bark := StandardMaterial3D.new()
	bark.albedo_color = Color(.20,.12,.065)
	bark.roughness = .92
	trunk.material_override = bark
	trunk.position.y = height_value * .5
	add_child(trunk)
	var collision := CollisionShape3D.new()
	var shape := CylinderShape3D.new()
	shape.radius = .28
	shape.height = height_value
	collision.shape = shape
	collision.position.y = height_value * .5
	add_child(collision)
	foliage = Node3D.new()
	foliage.position.y = height_value * .78
	add_child(foliage)
	leaf_material = ShaderMaterial.new()
	leaf_material.shader = load("res://shaders/grass.gdshader")
	leaf_material.set_shader_parameter("blade_color", Color(.08,.30,.12))
	for i in range(7):
		var leaves := MeshInstance3D.new()
		var sphere := SphereMesh.new()
		sphere.radius = rng.randf_range(.8,1.5)
		sphere.height = sphere.radius * 1.5
		sphere.radial_segments = 8
		sphere.rings = 5
		leaves.mesh = sphere
		leaves.material_override = leaf_material
		leaves.position = Vector3(rng.randf_range(-1.1,1.1),rng.randf_range(-.4,1.4),rng.randf_range(-1.1,1.1))
		leaves.scale = Vector3(1.0,.75,1.0)
		foliage.add_child(leaves)
	add_to_group("trees")


func take_damage(amount: float, impulse: Vector3 = Vector3.ZERO) -> void:
	if snapped_flag:
		return
	health -= amount
	if health <= 0.0:
		snapped_flag = true
		foliage.rotation.z = 1.25
		trunk.rotation.z = .65
		snapped.emit(global_position)
