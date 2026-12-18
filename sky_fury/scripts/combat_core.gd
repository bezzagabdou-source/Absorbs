extends RefCounted
## Portable combat math. The native SkyFuryCore GDExtension exposes the same API.
## Keeping this fallback makes headless QA possible without masking native failures.

static func create() -> RefCounted:
	if ClassDB.class_exists("SkyFuryCore"):
		return ClassDB.instantiate("SkyFuryCore") as RefCounted
	return load("res://scripts/combat_core.gd").new() as RefCounted


func segment_sphere_hit(a: Vector3, b: Vector3, center: Vector3, radius: float) -> bool:
	var ab := b - a
	var denom := ab.length_squared()
	if denom < 0.000001:
		return a.distance_squared_to(center) <= radius * radius
	var t := clampf((center - a).dot(ab) / denom, 0.0, 1.0)
	return a.lerp(b, t).distance_squared_to(center) <= radius * radius


func resolve_hit(damage: float, guarding: bool, parry: bool, dodging: bool, form: int) -> Dictionary:
	var result := {"damage": damage, "stun": 0.18, "ki_gain": damage * 0.22, "counter": false, "blocked": false}
	if dodging:
		result.damage = 0.0
		result.stun = 0.0
		result.counter = true
	elif parry and guarding:
		result.damage = damage * 0.08
		result.stun = 0.65
		result.counter = true
		result.ki_gain = 28.0
	elif guarding:
		result.damage = damage * 0.22
		result.stun = 0.08
		result.blocked = true
		result.ki_gain = 5.0
	else:
		result.damage = damage * (1.0 + form * 0.08)
	return result


func integrate_projectile(position: Vector3, velocity: Vector3, delta: float, gravity: float) -> Dictionary:
	var next_velocity := velocity + Vector3.DOWN * gravity * delta
	var next_position := position + next_velocity * delta
	return {"position": next_position, "velocity": next_velocity, "ground": next_position.y <= -18.0}


func fracture_chunks(center: Vector3, size: Vector3, count: int, seed_value: int) -> Array:
	var chunks: Array = []
	var rng := RandomNumberGenerator.new()
	rng.seed = seed_value
	for i in range(maxi(1, count)):
		var local := Vector3(rng.randf_range(-size.x * .42, size.x * .42), rng.randf_range(-size.y * .42, size.y * .42), rng.randf_range(-size.z * .42, size.z * .42))
		chunks.append({
			"position": center + local,
			"size": Vector3.ONE * rng.randf_range(.18, .55) * minf(minf(size.x, size.y), size.z),
			"velocity": Vector3(rng.randf_range(-7, 7), rng.randf_range(2, 10), rng.randf_range(-7, 7)),
			"angular": Vector3(rng.randf_range(-5, 5), rng.randf_range(-5, 5), rng.randf_range(-5, 5)),
		})
	return chunks


func ai_steering(position: Vector3, target: Vector3, style: int, difficulty: int) -> Vector3:
	var direction := (target - position).normalized()
	var side := direction.cross(Vector3.UP).normalized()
	var aggression := 0.65 + difficulty * 0.12
	if style == 1: # agile dancer circles before kicking
		return (direction * aggression + side * sin(Time.get_ticks_msec() * .002) * .55).normalized()
	if style == 2: # heavy fighter walks straight through guards
		return direction * 1.15
	if style == 3: # counter specialist keeps mid range
		return (direction * (0.25 if position.distance_to(target) < 5.0 else .8) + side * .35).normalized()
	if style == 4: # beam specialist favors long range
		return (direction * (0.15 if position.distance_to(target) < 12.0 else 1.0)).normalized()
	if style == 5: # boss uses aggressive aerial pressure
		return (direction + Vector3.UP * .25).normalized()
	return direction * aggression


func flight_step(velocity: Vector3, input: Vector2, delta: float, boost: bool) -> Vector3:
	var next := velocity
	next.x = move_toward(next.x, input.x * (30.0 if boost else 18.0), delta * 38.0)
	next.z = move_toward(next.z, input.y * (30.0 if boost else 18.0), delta * 38.0)
	next.y = move_toward(next.y, -input.y * 18.0 + 2.0, delta * 24.0)
	return next
