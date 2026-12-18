extends Node
## Spatial original audio, reverb zones, layered music and hit ducking.

var streams: Dictionary = {}
var sfx_players: Dictionary = {}
var music_players: Dictionary = {}
var ambience_players: Dictionary = {}
var music_target := -12.0
var current_music := "explore"
var duck_amount := 0.0
var rng := RandomNumberGenerator.new()

const SFX_NAMES := ["hit_light","hit_heavy","ki_blast","beam","explosion","glass","concrete","wind","sonic_boom","thunder","charge","battle_cry"]
const MUSIC_NAMES := ["explore","tension","battle","transform","victory"]


func setup() -> void:
	rng.seed = 0xA0D10
	_ensure_bus("Music")
	_ensure_bus("City")
	_ensure_bus("Forest")
	_ensure_bus("Sky")
	_add_reverb("City",.65,.35)
	_add_reverb("Forest",.35,.20)
	_add_reverb("Sky",.85,.12)
	_add_compressor("Music")
	for name in SFX_NAMES:
		var path := "res://assets/generated/audio/sfx/%s.wav" % name
		if ResourceLoader.exists(path):
			streams[name] = load(path)
			var pool: Array = []
			for i in range(3):
				var player := AudioStreamPlayer3D.new()
				player.stream = streams[name]
				player.unit_size = 8.0
				player.max_distance = 180.0
				player.bus = _zone_for_position(Vector3.ZERO)
				add_child(player)
				pool.append(player)
			sfx_players[name] = pool
	for name in MUSIC_NAMES:
		var path := "res://assets/generated/audio/music/%s.wav" % name
		if ResourceLoader.exists(path):
			var stream = load(path)
			if stream is AudioStreamWAV:
				stream.loop_mode = AudioStreamWAV.LOOP_FORWARD
			var player := AudioStreamPlayer.new()
			player.stream = stream
			player.bus = "Music"
			player.volume_db = -80.0
			add_child(player)
			music_players[name] = player
	for name in ["forest","city","sky"]:
		var path := "res://assets/generated/audio/ambience/%s.wav" % name
		if ResourceLoader.exists(path):
			var stream = load(path)
			if stream is AudioStreamWAV:
				stream.loop_mode = AudioStreamWAV.LOOP_FORWARD
			var player := AudioStreamPlayer3D.new()
			player.stream = stream
			player.bus = name.capitalize()
			player.unit_size = 30.0
			player.max_distance = 500.0
			player.volume_db = -20.0
			add_child(player)
			ambience_players[name] = player
			player.play()
	play_music("explore")


func _ensure_bus(bus_name: String) -> void:
	if AudioServer.get_bus_index(bus_name) != -1:
		return
	AudioServer.add_bus()
	var index := AudioServer.bus_count - 1
	AudioServer.set_bus_name(index,bus_name)
	AudioServer.set_bus_send(index,"Master")


func _add_reverb(bus_name: String, room: float, damping: float) -> void:
	var index := AudioServer.get_bus_index(bus_name)
	if index < 0:
		return
	var reverb := AudioEffectReverb.new()
	reverb.room_size = room
	reverb.damping = damping
	reverb.wet = .18
	reverb.dry = .82
	AudioServer.add_bus_effect(index,reverb)


func _add_compressor(bus_name: String) -> void:
	var index := AudioServer.get_bus_index(bus_name)
	if index < 0:
		return
	var compressor := AudioEffectCompressor.new()
	compressor.threshold = -18.0
	compressor.ratio = 4.0
	compressor.attack_us = 8000.0
	compressor.release_ms = 120.0
	AudioServer.add_bus_effect(index,compressor)
	if ClassDB.class_exists("AudioEffectLimiter"):
		var limiter = ClassDB.instantiate("AudioEffectLimiter")
		AudioServer.add_bus_effect(index,limiter)


func _zone_for_position(position_value: Vector3) -> String:
	if absf(position_value.x) < 230 and absf(position_value.z) < 230:
		return "City"
	if position_value.y > 35:
		return "Sky"
	return "Forest"


func play_sfx(name: String, position_value: Vector3 = Vector3.ZERO, strength: float = 1.0) -> void:
	if not sfx_players.has(name):
		return
	var pool: Array = sfx_players[name]
	var player: AudioStreamPlayer3D = pool[rng.randi_range(0,pool.size() - 1)]
	player.global_position = position_value
	player.bus = _zone_for_position(position_value)
	player.volume_db = linear_to_db(clampf(strength,.05,3.0)) - 5.0
	player.play()
	if name in ["hit_heavy","explosion","sonic_boom"]:
		duck(0.65)


func play_music(name: String) -> void:
	current_music = name
	for key in music_players:
		var player: AudioStreamPlayer = music_players[key]
		if key == name and not player.playing:
			player.volume_db = -80.0
			player.play()
	music_target = -12.0


func set_combat_intensity(value: float) -> void:
	if value > .65:
		play_music("battle")
	elif value > .25:
		play_music("tension")
	else:
		play_music("explore")


func duck(amount: float) -> void:
	duck_amount = maxf(duck_amount,amount)


func _process(delta: float) -> void:
	duck_amount = move_toward(duck_amount,0.0,delta * 1.8)
	for key in music_players:
		var player: AudioStreamPlayer = music_players[key]
		var desired := (-12.0 if key == current_music else -80.0) - (duck_amount * 12.0 if key == current_music else 0.0)
		if key == current_music and not player.playing:
			player.volume_db = -80.0
			player.play()
		player.volume_db = lerpf(player.volume_db,desired,delta * 5.0)
