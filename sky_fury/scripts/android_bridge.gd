extends RefCounted
## Optional Kotlin singleton bridge. Desktop falls back to no-op safely.

var android
var available := false


func _init() -> void:
	if Engine.has_singleton("SkyFuryAndroid"):
		android = Engine.get_singleton("SkyFuryAndroid")
		available = android != null


func haptic(strength: float = 1.0) -> void:
	if available:
		android.haptic(clampf(strength,0.0,1.0))


func immersive(enabled: bool = true) -> void:
	if available:
		android.set_immersive(enabled)


func keep_screen_on(enabled: bool = true) -> void:
	if available:
		android.set_keep_screen_on(enabled)


func back_to_game() -> void:
	if available:
		android.request_back_to_game()


func thermal_state() -> String:
	if available:
		return str(android.get_thermal_state())
	return "unknown"


func performance_hint(level: int) -> void:
	if available:
		android.set_performance_hint(level)
