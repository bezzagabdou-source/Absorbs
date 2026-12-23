class_name Store
## What the player keeps: coins, cars, paints, records and settings.
const FILE := "user://save.json"
const START := {"coins": 500, "owned": ["hatch"], "car": "hatch", "paint": {"hatch": "yellow", "coupe": "red", "suv": "green", "super": "blue"}, "best": {}, "tier": "auto", "time": "sunset", "weather": "rain", "sound": 0.8, "steer": "arrows", "units": "kmh", "help": false}
static var data: Dictionary = START.duplicate(true)
static func read() -> void:
	data = START.duplicate(true)
	for f in [FILE, FILE + ".old"]:
		if not FileAccess.file_exists(f): continue
		var s = JSON.parse_string(FileAccess.get_file_as_string(f))
		if not s is Dictionary: continue
		for k in START: if s.has(k) and typeof(s[k]) == typeof(START[k]) or (s.has(k) and START[k] is int): data[k] = s[k]
		for k in START.paint: if not data.paint.has(k): data.paint[k] = START.paint[k]
		data.coins = int(data.coins)
		return
static func write() -> void:
	# written beside the old file first: a phone that switches off halfway never loses the save
	var f := FileAccess.open(FILE + ".new", FileAccess.WRITE)
	if not f: return
	f.store_string(JSON.stringify(data)); f.close()
	var d := DirAccess.open("user://")
	if d.file_exists("save.json"): d.rename("save.json", "save.json.old")
	d.rename("save.json.new", "save.json")
