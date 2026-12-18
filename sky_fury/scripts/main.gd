extends Node3D
## Sky Fury continuous run controller and scene wiring.

const ARENA = preload("res://scripts/arena.gd")
const FIGHTER = preload("res://scripts/fighter.gd")
const AI = preload("res://scripts/ai_controller.gd")
const VFX = preload("res://scripts/vfx.gd")
const AUDIO = preload("res://scripts/audio_director.gd")
const UI = preload("res://scripts/ui.gd")
const SAVE = preload("res://scripts/save_manager.gd")
const COMBAT = preload("res://scripts/combat_core.gd")
const ANDROID = preload("res://scripts/android_bridge.gd")

var fighter_data: Array = []
var save_data
var combat
var android
var arena
var player
var enemy
var vfx
var audio
var ui
var camera: Camera3D
var state := "menu"
var paused := false
var mode := "story"
var selected_fighter := 0
var selected_mode := "story"
var current_quality := 1
var camera_yaw := 0.0
var camera_pitch := -.22
var camera_distance := 8.5
var camera_trauma := 0.0
var camera_finisher := 0.0
var combo_count := 0
var max_combo := 0
var wave := 1
var rings_passed := 0
var run_elapsed := 0.0
var race_elapsed := 0.0
var status_message := ""
var last_xp := 0
var destruction_count := 0
var game_over_handled := false
var boss_phase_triggered := false
var hitstop_remaining := 0.0
var slowmo_remaining := 0.0
var performance_timer := 0.0
var measured_fps := 0.0
var daily_seed := 0


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	_load_fighters()
	save_data = SAVE.new()
	save_data.load_save()
	combat = COMBAT.create()
	android = ANDROID.new()
	current_quality = int(save_data.settings.get("quality",1))
	Engine.max_fps = int(save_data.settings.get("fps_cap",60))
	daily_seed = int(Time.get_datetime_string_from_system().replace("-","").replace(":","").replace("T","").replace(" ","").substr(0,8))
	_build_menu_world()
	if "--selftest" in OS.get_cmdline_user_args():
		call_deferred("_run_selftest")


func _load_fighters() -> void:
	var path := "res://assets/generated/fighters.json"
	if FileAccess.file_exists(path):
		var parsed = JSON.parse_string(FileAccess.get_file_as_string(path))
		if parsed is Dictionary and parsed.get("fighters") is Array:
			fighter_data = parsed.fighters
	if fighter_data.is_empty():
		# Small original fallback roster; the release build always generates the full data set.
		var names := ["REN KAI","KAIA VOSS","BRONT AXE","SERA QUIET","TOR VOLT","NYX SOL"]
		for i in range(6):
			fighter_data.append({"id":"fighter_%d" % i,"name":names[i],"build":1.0 + (i % 3) * .1,"cloth":[.1,.2,.3],"skin":[.7,.45,.3],"hair":[.1,.1,.15],"aura":[.2,.8,1],"accent":[1,.4,.1],"forms":[{"name":"Base","max_health":1000,"speed":1.0,"damage":1.0,"aura":[.2,.8,1]},{"name":"Power-up","max_health":1100,"speed":1.1,"damage":1.2,"aura":[.2,.8,1]},{"name":"Ultimate","max_health":1250,"speed":1.2,"damage":1.4,"aura":[1,.4,.1]},{"name":"Final","max_health":1400,"speed":1.3,"damage":1.6,"aura":[1,.8,.2]}],"combo":[]})


func _reset_scene() -> void:
	for child in get_children():
		remove_child(child)
		child.queue_free()
	player = null
	enemy = null
	arena = null
	vfx = null
	audio = null
	ui = null
	camera = null


func _build_menu_world() -> void:
	get_tree().paused = false
	hitstop_remaining = 0.0
	slowmo_remaining = 0.0
	Engine.time_scale = 1.0
	_reset_scene()
	state = "menu"
	paused = false
	arena = ARENA.new()
	add_child(arena)
	arena.build(current_quality)
	camera = Camera3D.new()
	camera.fov = 62.0
	camera.far = 1600.0
	camera.position = Vector3(115,72,165)
	add_child(camera)
	camera.current = true
	arena.configure_camera(camera)
	camera.look_at(Vector3(0,8,0))
	ui = UI.new()
	add_child(ui)
	ui.setup(self)


func start_run(fighter_index: int, mode_id: String, quality_level: int = -1) -> void:
	get_tree().paused = false
	hitstop_remaining = 0.0
	slowmo_remaining = 0.0
	Engine.time_scale = 1.0
	selected_fighter = clampi(fighter_index,0,fighter_data.size() - 1)
	selected_mode = mode_id
	mode = mode_id
	if quality_level >= 0:
		current_quality = clampi(quality_level,0,2)
		save_data.settings.quality = current_quality
		save_data.save()
	_reset_scene()
	state = "playing"
	paused = false
	game_over_handled = false
	boss_phase_triggered = false
	combo_count = 0
	max_combo = 0
	wave = 1
	rings_passed = 0
	run_elapsed = 0.0
	race_elapsed = 0.0
	destruction_count = 0
	status_message = "FIGHT!"
	arena = ARENA.new()
	add_child(arena)
	arena.build(current_quality)
	arena.building_fractured.connect(_on_building_fractured)
	arena.vehicle_exploded.connect(_on_vehicle_exploded)
	arena.tree_snapped.connect(_on_tree_snapped)
	vfx = VFX.new()
	add_child(vfx)
	vfx.setup(combat,current_quality)
	audio = AUDIO.new()
	add_child(audio)
	audio.setup()
	var stage := int(save_data.story_progress) if mode == "story" else 0
	var enemy_index := (selected_fighter + stage + 1) % fighter_data.size()
	if mode == "story" and stage >= 9:
		enemy_index = 5
	player = _make_fighter(selected_fighter,true,Vector3(0,0,18))
	if mode != "race":
		enemy = _make_fighter(enemy_index,false,Vector3(0,0,-14))
		player.opponent = enemy
		enemy.opponent = player
		var difficulty := clampi(1 + int(stage / 4),0,2)
		if mode == "training":
			difficulty = 0
		if mode == "daily":
			difficulty = 2
		enemy.ai = AI.new()
		enemy.ai.setup(enemy,player,enemy_index,difficulty,daily_seed + stage * 31 + wave * 101)
		if mode == "training":
			enemy.max_health = 999999.0
			enemy.health = enemy.max_health
	camera = Camera3D.new()
	camera.fov = 65.0
	camera.near = .08
	camera.far = 1600.0
	add_child(camera)
	camera.current = true
	arena.configure_camera(camera)
	camera.position = player.global_position + Vector3(0,5,9)
	camera.look_at(player.global_position + Vector3.UP * 1.2)
	ui = UI.new()
	add_child(ui)
	ui.setup(self)
	ui.show_hud()
	if mode == "race":
		arena.create_race_rings()
		status_message = "Pass through all 12 rings!"
	audio.play_music("battle")
	android.immersive(true)
	android.keep_screen_on(true)


func _make_fighter(index: int, controlled: bool, spawn: Vector3):
	var fighter = FIGHTER.new()
	fighter.position = Vector3(spawn.x,arena.get_height(spawn.x,spawn.z) + .15,spawn.z)
	fighter.setup(fighter_data[index],index,controlled,self,combat)
	add_child(fighter)
	fighter.last_safe_position = fighter.global_position
	fighter.effect_requested.connect(_on_effect)
	fighter.defeated.connect(_on_defeated)
	fighter.transformed.connect(_on_transformed)
	return fighter


func _process(delta: float) -> void:
	if hitstop_remaining > 0.0 or slowmo_remaining > 0.0:
		var unscaled_delta := delta / maxf(Engine.time_scale, .001)
		hitstop_remaining = maxf(0.0, hitstop_remaining - unscaled_delta)
		slowmo_remaining = maxf(0.0, slowmo_remaining - unscaled_delta)
		if hitstop_remaining > 0.0:
			Engine.time_scale = .06
		elif slowmo_remaining > 0.0:
			Engine.time_scale = .28
		else:
			Engine.time_scale = 1.0
	if state == "menu":
		if camera:
			var t := Time.get_ticks_msec() * .00008
			camera.position = Vector3(sin(t) * 150,70,cos(t) * 150)
			camera.look_at(Vector3(0,8,0))
		return
	if state != "playing" or paused:
		return
	run_elapsed += delta
	camera_trauma = maxf(0.0,camera_trauma - delta * 1.8)
	camera_finisher = maxf(0.0,camera_finisher - delta * .35)
	_update_camera(delta)
	if mode == "race":
		race_elapsed += delta
		_check_race()
	if player and is_instance_valid(player) and player.is_flying:
		save_data.stats.flight_seconds = float(save_data.stats.get("flight_seconds",0.0)) + delta
	if ui and is_instance_valid(ui):
		ui.update_hud()
	performance_timer += delta
	if performance_timer >= 5.0:
		performance_timer = 0.0
		_measure_performance()


func _update_camera(_delta: float) -> void:
	if not camera or not player or not is_instance_valid(player):
		return
	var target: Vector3 = player.global_position + Vector3.UP * 1.25
	var distance := camera_distance
	if enemy and is_instance_valid(enemy) and not enemy.defeated_flag:
		var midpoint: Vector3 = (player.global_position + enemy.global_position) * .5 + Vector3.UP * 1.2
		target = target.lerp(midpoint,.55)
		distance = clampf(player.global_position.distance_to(enemy.global_position) * .72 + 4.0,6.0,15.0)
	var offset := Vector3(sin(camera_yaw) * distance,4.8 + camera_pitch * 8.0,cos(camera_yaw) * distance)
	if camera_finisher > 0.0:
		offset = offset * .55 + Vector3(2.5,1.0,-2.0)
	var desired := target + offset
	if camera_trauma > 0.0:
		desired += Vector3(randf_range(-1,1),randf_range(-1,1),randf_range(-1,1)) * camera_trauma * .32
	camera.position = camera.position.lerp(desired,clampf(_delta * 7.0,.05,1.0))
	camera.look_at(target)
	camera.fov = lerpf(camera.fov,62.0 + (15.0 if camera_finisher > 0 else 0.0) - clampf(distance - 8.0,0,8) * .5,_delta * 4.0)


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("pause") and state == "playing":
		if ui and is_instance_valid(ui) and ui.current_screen == "settings":
			ui._close_settings()
		elif paused:
			if ui and is_instance_valid(ui):
				ui.resume()
		else:
			if ui and is_instance_valid(ui):
				ui.show_pause()
		get_viewport().set_input_as_handled()


func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_GO_BACK_REQUEST and state == "playing":
		if ui and is_instance_valid(ui):
			if ui.current_screen == "settings":
				ui._close_settings()
			elif paused:
				ui.resume()
			else:
				ui.show_pause()


func _on_effect(kind: String, position_value: Vector3, strength: float) -> void:
	if not vfx:
		return
	match kind:
		"impact", "hit":
			vfx.impact(position_value,strength,kind)
			audio.play_sfx("hit_heavy" if strength > 1.4 else "hit_light",position_value,strength)
			arena.apply_shockwave(position_value,strength)
		"ki_charge":
			audio.play_sfx("charge",position_value,strength)
		"beam":
			vfx.impact(position_value,strength,"beam")
			audio.play_sfx("beam",position_value,strength)
		"transformation_charge":
			audio.play_sfx("charge",position_value,strength)
			vfx.transformation(position_value,int(strength))
		"transformation":
			vfx.transformation(position_value,int(strength))
			audio.play_sfx("thunder",position_value,1.4)
			camera_trauma = 1.0
		"sonic_boom":
			vfx.sonic_boom(position_value,strength)
			audio.play_sfx("sonic_boom",position_value,strength)
		"takeoff", "double_jump":
			vfx.impact(position_value,.7,kind)
			arena.apply_shockwave(position_value,1.2)
		"defeat":
			vfx.explosion(position_value,1.4)
		"dodge":
			vfx.impact(position_value,.4,"dodge")
		"ultimate_hit":
			vfx.explosion(position_value,1.2)


func on_attack_landed(attacker, target, damage: float, kind: String) -> void:
	if attacker == player:
		combo_count += 1
		max_combo = maxi(max_combo,combo_count)
		save_data.stats.max_combo = maxi(int(save_data.stats.get("max_combo",0)),max_combo)
	camera_trauma = minf(1.4,camera_trauma + damage / 35.0)
	hit_stop(clampf(.025 + damage * .001,.025,.11))
	android.haptic(clampf(damage / 35.0,.2,1.0))
	damage_environment(target.global_position,damage * .8)
	if max_combo >= 10:
		save_data.achievement("combo_10")


func on_fighter_hit(target, _source, damage: float, kind: String) -> void:
	if target == player:
		camera_trauma = minf(1.5,camera_trauma + damage / 28.0)
	if damage > 35.0:
		audio.play_sfx("explosion",target.global_position,.8)


func on_counter(_target, _source) -> void:
	hit_stop(.12)
	camera_trauma = 1.0
	status_message = "PERFECT COUNTER!"


func on_transformation_started(fighter) -> void:
	status_message = "%s  ·  TRANSFORMATION" % fighter.fighter_data.get("name","")
	audio.play_music("transform")
	if fighter == player:
		save_data.achievement("transform")


func on_finisher_started(_fighter) -> void:
	camera_finisher = 1.0
	slowmo_remaining = .9
	Engine.time_scale = .28
	status_message = "CINEMATIC ULTIMATE!"


func _on_transformed(fighter, stage: int) -> void:
	status_message = "%s  ·  %s FORM" % [fighter.fighter_data.get("name",""),fighter.form_names[stage]]
	audio.play_sfx("battle_cry",fighter.global_position,1.2)
	if fighter == player:
		save_data.unlock_forms(fighter.fighter_data.id,stage + 1)


func _on_defeated(fighter) -> void:
	if game_over_handled:
		return
	if fighter == enemy:
		if mode == "survival" and wave < 5:
			game_over_handled = true
			status_message = "WAVE CLEARED!"
			var timer := get_tree().create_timer(1.4)
			timer.timeout.connect(_spawn_next_wave)
		elif mode == "training":
			_reset_training_enemy()
		else:
			_handle_victory()
	elif fighter == player:
		_handle_defeat()


func _spawn_next_wave() -> void:
	if state != "playing":
		return
	wave += 1
	game_over_handled = false
	if is_instance_valid(enemy):
		enemy.queue_free()
	var enemy_index := (selected_fighter + wave) % fighter_data.size()
	enemy = _make_fighter(enemy_index,false,Vector3(0,0,-14))
	player.opponent = enemy
	enemy.opponent = player
	enemy.ai = AI.new()
	enemy.ai.setup(enemy,player,enemy_index,mini(2,int(wave / 2)),daily_seed + wave * 101)
	player.health = minf(player.max_health,player.health + player.max_health * .25)
	status_message = "WAVE %d" % wave


func _reset_training_enemy() -> void:
	game_over_handled = false
	enemy.defeated_flag = false
	enemy.health = enemy.max_health
	enemy.action_name = ""
	enemy.action_timer = 0.0
	enemy.position = Vector3(0,arena.get_height(0,-14) + .15,-14)


func _handle_victory() -> void:
	if state != "playing":
		return
	state = "results"
	paused = true
	game_over_handled = true
	last_xp = 100 + wave * 25 + max_combo * 5
	if mode == "race":
		last_xp = 250
	save_data.stats.fights = int(save_data.stats.get("fights",0)) + 1
	save_data.stats.wins = int(save_data.stats.get("wins",0)) + 1
	save_data.add_xp(last_xp)
	if mode == "story":
		save_data.story_progress = mini(10,int(save_data.story_progress) + 1)
		var next_index := (selected_fighter + int(save_data.story_progress)) % fighter_data.size()
		save_data.unlock_fighter(fighter_data[next_index].id)
	if mode == "race" or rings_passed >= 12:
		save_data.achievement("race_complete")
	save_data.save()
	audio.play_music("victory")
	if ui and is_instance_valid(ui):
		ui.show_results(true)


func _handle_defeat() -> void:
	if state != "playing":
		return
	state = "results"
	paused = true
	game_over_handled = true
	last_xp = 25 + max_combo * 2
	save_data.stats.fights = int(save_data.stats.get("fights",0)) + 1
	save_data.add_xp(last_xp)
	save_data.save()
	if ui and is_instance_valid(ui):
		ui.show_results(false)


func next_fight() -> void:
	start_run(selected_fighter,"story",current_quality)


func rematch() -> void:
	start_run(selected_fighter,mode,current_quality)


func return_to_menu() -> void:
	Engine.time_scale = 1.0
	_build_menu_world()


func hit_stop(duration: float) -> void:
	hitstop_remaining = maxf(hitstop_remaining, duration)
	Engine.time_scale = .06


func damage_environment(position_value: Vector3, damage: float) -> void:
	if not arena:
		return
	for building in arena.buildings:
		if is_instance_valid(building) and not building.destroyed and building.global_position.distance_to(position_value) < maxf(building.building_size.x,building.building_size.z) * .75 + 2.0:
			building.take_damage(damage)
	for car in arena.vehicles:
		if is_instance_valid(car) and not car.exploded_flag and car.global_position.distance_to(position_value) < 4.0:
			car.take_damage(damage,(car.global_position - position_value).normalized() * damage * 8.0)
	for tree in arena.trees:
		if is_instance_valid(tree) and not tree.snapped_flag and tree.global_position.distance_to(position_value) < 2.5:
			tree.take_damage(damage)


func _on_building_fractured(center: Vector3, size: Vector3, material_name: String) -> void:
	destruction_count += 1
	vfx.spawn_debris(center,size,18 if current_quality < 2 else 28,material_name)
	vfx.explosion(center + Vector3.UP * size.y * .25,.55)
	audio.play_sfx("glass" if material_name == "glass" else "concrete",center,1.2)
	arena.apply_shockwave(center,2.0)
	save_data.stats.destruction = int(save_data.stats.get("destruction",0)) + 1
	if destruction_count >= 5:
		save_data.achievement("destruction_5")


func _on_vehicle_exploded(position_value: Vector3) -> void:
	vfx.explosion(position_value,2.0)
	audio.play_sfx("explosion",position_value,1.5)
	for fighter in [player,enemy]:
		if fighter and is_instance_valid(fighter) and fighter.global_position.distance_to(position_value) < 9.0:
			fighter.receive_hit(35.0,(fighter.global_position - position_value).normalized() * 14.0 + Vector3.UP * 5.0,"explosion",player)
	damage_environment(position_value,80.0)


func _on_tree_snapped(position_value: Vector3) -> void:
	vfx.spawn_debris(position_value + Vector3.UP * 2,Vector3(1,4,1),8,"dirt")
	audio.play_sfx("concrete",position_value,.65)


func _check_race() -> void:
	if not player or not arena:
		return
	for i in range(arena.race_rings.size()):
		var ring = arena.race_rings[i]
		if is_instance_valid(ring) and ring.visible and player.global_position.distance_to(ring.global_position) < 4.0:
			ring.visible = false
			rings_passed += 1
			audio.play_sfx("ki_blast",ring.global_position,.6)
			if rings_passed >= arena.race_rings.size():
				_handle_victory()
	if race_elapsed > 120.0:
		_handle_defeat()


func set_language(language: String) -> void:
	save_data.settings.language = language
	save_data.save()


func set_quality(level: int) -> void:
	current_quality = clampi(level,0,2)
	save_data.settings.quality = current_quality
	save_data.save()
	if state == "menu":
		_build_menu_world()
	else:
		status_message = "Quality tier saved — applies on the next run."


func set_fps_cap(value: int) -> void:
	save_data.settings.fps_cap = value
	Engine.max_fps = value
	save_data.save()


func _measure_performance() -> void:
	measured_fps = Performance.get_monitor(Performance.TIME_FPS)
	var viewport := get_viewport()
	if measured_fps < 45.0 and viewport.scaling_3d_scale > .65:
		viewport.scaling_3d_scale = maxf(.65,viewport.scaling_3d_scale - .10)
		android.performance_hint(1)
	elif measured_fps > 58.0 and viewport.scaling_3d_scale < 1.0:
		viewport.scaling_3d_scale = minf(1.0,viewport.scaling_3d_scale + .05)
		android.performance_hint(0)
	var report := {"fps":measured_fps,"resolution_scale":viewport.scaling_3d_scale,"quality":current_quality,"debris":vfx.debris.size() if vfx else 0,"memory_mb":Performance.get_monitor(Performance.MEMORY_STATIC) / 1048576.0,"timestamp":Time.get_unix_time_from_system()}
	var file := FileAccess.open("user://performance.json",FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify(report))


func _run_selftest() -> void:
	# Run the real AI-vs-AI fight on a deterministic clock; no damage cheats.
	# CI supplies --fixed-fps 60, so 300 simulated seconds do not depend on wall time.
	start_run(0,"free",0)
	await get_tree().process_frame
	player.is_player = false
	player.ai = AI.new()
	player.ai.setup(player,enemy,0,1,42)
	enemy.ai.setup(enemy,player,1,1,43)
	var start_msec := Time.get_ticks_msec()
	var start_frame := Engine.get_physics_frames()
	var physics_hz := Engine.get_physics_ticks_per_second()
	while state == "playing" and float(Engine.get_physics_frames() - start_frame) / physics_hz < 300.0:
		await get_tree().physics_frame
	Engine.time_scale = 1.0
	var report := {"passed":state == "results","state":state,"elapsed_ms":Time.get_ticks_msec() - start_msec,"simulation_seconds":float(Engine.get_physics_frames() - start_frame) / physics_hz,"player_health":player.health if player else -1,"enemy_health":enemy.health if enemy else -1,"combo":max_combo,"destruction":destruction_count}
	var file := FileAccess.open("user://selftest.json",FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify(report))
	print("SELFTEST ",JSON.stringify(report))
	get_tree().quit(0 if report.passed else 1)
