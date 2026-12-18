extends RefCounted
## Versioned JSON progression and settings save.

const SAVE_PATH := "user://sky_fury_save.json"
const VERSION := 1

var data: Dictionary = {}

# Read/write the canonical dictionary through properties so gameplay code can use
# save_data.settings.quality and save_data.story_progress without losing saves.
var settings: Dictionary:
	get:
		return data.get("settings", {})
	set(value):
		data["settings"] = value
var stats: Dictionary:
	get:
		return data.get("stats", {})
	set(value):
		data["stats"] = value
var layout: Dictionary:
	get:
		return data.get("layout", {})
	set(value):
		data["layout"] = value
var unlocked_fighters: Array:
	get:
		return data.get("unlocked_fighters", [])
	set(value):
		data["unlocked_fighters"] = value
var unlocked_forms: Dictionary:
	get:
		return data.get("unlocked_forms", {})
	set(value):
		data["unlocked_forms"] = value
var achievements: Array:
	get:
		return data.get("achievements", [])
	set(value):
		data["achievements"] = value
var xp: int:
	get:
		return int(data.get("xp", 0))
	set(value):
		data["xp"] = value
var level: int:
	get:
		return int(data.get("level", 1))
	set(value):
		data["level"] = value
var story_progress: int:
	get:
		return int(data.get("story_progress", 0))
	set(value):
		data["story_progress"] = value


func _defaults() -> Dictionary:
	return {
		"version": VERSION,
		"xp": 0,
		"level": 1,
		"story_progress": 0,
		"unlocked_fighters": ["ren","kaia","bront"],
		"unlocked_forms": {"ren":1,"kaia":1,"bront":1},
		"achievements": [],
		"settings": {"quality":1,"fps_cap":60,"language":"en","sensitivity":1.0,"subtitles":true,"touch":true,"opacity":.62,"button_scale":1.0},
		"layout": {},
		"stats": {"fights":0,"wins":0,"max_combo":0,"destruction":0,"flight_seconds":0.0},
	}


func load_save() -> void:
	data = _defaults()
	if not FileAccess.file_exists(SAVE_PATH):
		return
	var parsed = JSON.parse_string(FileAccess.get_file_as_string(SAVE_PATH))
	if not parsed is Dictionary or int(parsed.get("version",0)) != VERSION:
		return
	# Merge known fields while preserving forward-compatible unknown values.
	for key in data:
		if parsed.has(key):
			if data[key] is Dictionary and parsed[key] is Dictionary:
				for subkey in data[key]:
					if parsed[key].has(subkey):
						data[key][subkey] = parsed[key][subkey]
			else:
				data[key] = parsed[key]


func save() -> bool:
	var file := FileAccess.open(SAVE_PATH,FileAccess.WRITE)
	if not file:
		return false
	file.store_string(JSON.stringify(data,"\t"))
	return true


func add_xp(amount: int) -> void:
	data.xp = int(data.xp) + amount
	data.level = 1 + int(int(data.xp) / 500)
	save()


func unlock_fighter(id: String) -> void:
	if not data.unlocked_fighters.has(id):
		data.unlocked_fighters.append(id)
		save()


func unlock_forms(id: String, stage: int) -> void:
	if not data.unlocked_forms.has(id) or int(data.unlocked_forms[id]) < stage:
		data.unlocked_forms[id] = stage
		save()


func achievement(id: String) -> void:
	if not data.achievements.has(id):
		data.achievements.append(id)
		add_xp(100)


func setting(key: String, value = null):
	if value == null:
		return data.settings.get(key)
	data.settings[key] = value
	save()
