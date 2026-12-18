extends RefCounted
## Utility/behavior-tree hybrid AI with three difficulties and habit adaptation.

var fighter
var opponent
var style := 0
var difficulty := 1
var think_timer := 0.0
var desired_range := 2.2
var player_light_rate := 0.0
var player_heavy_rate := 0.0
var last_player_action := ""
var action_memory: Array[String] = []
var rng := RandomNumberGenerator.new()


func setup(owner_fighter, target, fighter_style: int, level: int, seed_value: int = 0) -> void:
	fighter = owner_fighter
	opponent = target
	style = fighter_style
	difficulty = clampi(level, 0, 2)
	rng.seed = seed_value if seed_value != 0 else int(Time.get_unix_time_from_system()) + fighter_style * 97
	desired_range = [2.0, 1.8, 2.5, 4.5, 10.0, 3.0][style % 6]


func update(delta: float) -> void:
	if not is_instance_valid(fighter) or not is_instance_valid(opponent) or fighter.defeated_flag:
		return
	think_timer -= delta
	var to_target: Vector3 = opponent.global_position - fighter.global_position
	var distance := to_target.length()
	var steering: Vector3 = fighter.combat.ai_steering(fighter.global_position, opponent.global_position, style, difficulty)
	# Utility scores choose a behavior; the behavior tree then executes it.
	var scores := {"chase": 1.0, "attack": 0.0, "guard": 0.0, "dodge": 0.0, "ki": 0.0, "fly": 0.0, "transform": 0.0}
	scores.chase = clampf((distance - desired_range) / 8.0, 0.0, 1.0)
	scores.attack = clampf(1.0 - absf(distance - desired_range) / 4.0, 0.0, 1.0) * (0.65 + difficulty * .18)
	scores.ki = clampf((distance - 5.0) / 18.0, 0.0, 1.0) * (0.35 + difficulty * .2)
	scores.fly = clampf((opponent.global_position.y - fighter.global_position.y - 2.0) / 8.0, 0.0, 1.0) + clampf((distance - 25.0) / 30.0, 0.0, .5)
	scores.transform = 1.0 if fighter.ki >= 55.0 and fighter.form < 3 and rng.randf() < .012 + difficulty * .008 else 0.0
	if opponent.action_name == "light" or opponent.action_name == "heavy":
		scores.guard = .75 + difficulty * .12
		scores.dodge = .35 + difficulty * .15
	# Adaptation: repeated light attacks make the AI guard more; heavy attacks make it dodge.
	if opponent.action_name != last_player_action and opponent.action_name in ["light", "heavy"]:
		action_memory.append(opponent.action_name)
		if action_memory.size() > 8:
			action_memory.pop_front()
		last_player_action = opponent.action_name
	var light_count := action_memory.count("light")
	var heavy_count := action_memory.count("heavy")
	scores.guard += light_count * .07
	scores.dodge += heavy_count * .09
	# Pick the highest utility with a small deterministic personality jitter.
	var best: String = "chase"
	var best_score := -1.0
	for key in scores:
		var score: float = scores[key] + rng.randf_range(-.08, .08)
		if score > best_score:
			best_score = score
			best = key
	fighter.external_move = Vector2(steering.x, steering.z)
	fighter.ai_fly_request = best == "fly" and distance > 8.0
	if think_timer > 0.0:
		return
	think_timer = rng.randf_range(.10, .28) / (1.0 + difficulty * .18)
	match best:
		"attack":
			if distance < desired_range + 1.0:
				fighter.request_action("heavy" if rng.randf() < .22 + style * .025 else "light")
		"ki":
			if fighter.ki >= 25.0:
				if fighter.super_meter >= 100.0 or fighter.ki >= 50.0:
					fighter.request_action("special")
				else:
					fighter.request_action("ki")
		"guard":
			fighter.request_action("guard")
		"dodge":
			fighter.request_action("dodge")
		"transform":
			fighter.request_action("transform")
		"fly":
			fighter.request_action("jump")
		_:
			if distance < desired_range and rng.randf() < .35:
				fighter.request_action("light")
