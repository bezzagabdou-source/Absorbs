extends SceneTree
## Headless smoke tests for the portable/native combat boundary and save model.

var failures: Array[String] = []
var checks := 0


func _initialize() -> void:
	call_deferred("_run")


func _check(condition: bool, label: String) -> void:
	checks += 1
	if not condition:
		failures.append(label)
		printerr("TEST FAIL: ", label)


func _run() -> void:
	var fallback = load("res://scripts/combat_core.gd").new()
	_check(fallback.segment_sphere_hit(Vector3.ZERO, Vector3(2, 0, 0), Vector3(1, 0, 0), .5), "segment hit")
	_check(not fallback.segment_sphere_hit(Vector3.ZERO, Vector3(2, 0, 0), Vector3(1, 3, 0), .5), "segment miss")
	var guarded: Dictionary = fallback.resolve_hit(100.0, true, false, false, 0)
	_check(is_equal_approx(float(guarded.damage), 22.0), "guard resolution")
	var dodged: Dictionary = fallback.resolve_hit(100.0, false, false, true, 0)
	_check(is_zero_approx(float(dodged.damage)), "dodge resolution")
	var step: Dictionary = fallback.integrate_projectile(Vector3.ZERO, Vector3(10, 0, 0), .5, 2.0)
	# Semi-implicit Euler: update velocity first, then integrate position with it.
	_check(step.position.is_equal_approx(Vector3(5, -.5, 0)), "projectile integration")
	_check(fallback.fracture_chunks(Vector3.ZERO, Vector3.ONE * 4, 7, 42).size() == 7, "fracture count")
	_check(fallback.ai_steering(Vector3.ZERO, Vector3(4, 0, 0), 1, 1).length() > 0.0, "AI steering")
	_check(fallback.flight_step(Vector3.ZERO, Vector2(1, 0), .1, false).x > 0.0, "flight step")

	var fighter = load("res://scripts/fighter.gd").new()
	fighter._start_melee("light")
	_check(fighter.attack_index == 0, "first combo step")
	fighter.combo_window = 0.0
	fighter._start_melee("light")
	_check(fighter.attack_index == 0, "combo restart after window")
	fighter.dodge_timer = .32
	fighter.invulnerable = .28
	fighter._update_timers(.4)
	_check(is_zero_approx(fighter.dodge_timer), "dodge timer expiry")
	_check(is_zero_approx(fighter.invulnerable), "dodge invulnerability expiry")
	fighter.free()

	var probe = load("res://tests/fighter_probe.gd").new()
	probe.ki = 80.0
	probe._start_special()
	_check(probe.requested_ki_kind == "beam", "beam ki selection")
	probe.action_name = ""
	probe.requested_ki_kind = ""
	probe.ki = 60.0
	probe._start_special()
	_check(probe.requested_ki_kind == "sphere", "sphere ki selection")
	probe.action_name = ""
	probe.requested_ki_kind = ""
	probe.ki = 30.0
	probe._start_special()
	_check(probe.requested_ki_kind.is_empty(), "insufficient ki rejection")
	probe.super_meter = 100.0
	probe._start_special()
	_check(probe.action_name == "ultimate", "ultimate selection")
	probe.free()

	var save = load("res://scripts/save_manager.gd").new()
	save.load_save()
	save.settings.quality = 2
	save.story_progress = 4
	save.stats.fights = 3
	_check(int(save.settings.quality) == 2, "save settings property")
	_check(save.story_progress == 4, "save story property")
	_check(int(save.stats.fights) == 3, "save stats property")

	var native_available := ClassDB.class_exists("SkyFuryCore")
	if native_available:
		var native = ClassDB.instantiate("SkyFuryCore")
		_check(native != null, "native class instantiation")
		if native:
			_check(native.segment_sphere_hit(Vector3.ZERO, Vector3(2, 0, 0), Vector3(1, 0, 0), .5), "native segment hit")
			_check(is_equal_approx(float(native.resolve_hit(100.0, true, false, false, 0).damage), 22.0), "native guard resolution")
	else:
		printerr("TEST INFO: SkyFuryCore is not registered; fallback tests only")

	print("TEST SUMMARY checks=", checks, " failures=", failures.size(), " native=", native_available)
	quit(0 if failures.is_empty() else 1)
