class_name Controls extends Node
## Touch, keyboard and gamepad feed one smooth set of pedals and steering.
signal action(name: String)
var throttle := 0.0; var brake := 0.0; var steer := 0.0; var hand := false; var enabled := false; var touch := {"left": false, "right": false, "gas": false, "brake": false, "hand": false}; var wheel := 0.0; var use_wheel := false; var auto := Callable()
const KEYS := {KEY_C: "camera", KEY_R: "reset", KEY_ESCAPE: "pause", KEY_P: "pause", KEY_H: "horn", KEY_T: "time", KEY_Y: "weather"}
const PAD := {JOY_BUTTON_Y: "camera", JOY_BUTTON_B: "reset", JOY_BUTTON_START: "pause", JOY_BUTTON_X: "horn"}
func _unhandled_input(e: InputEvent) -> void:
	var a := ""; if e is InputEventKey and not e.echo: a = KEYS.get(e.physical_keycode, "")
	elif e is InputEventJoypadButton: a = PAD.get(e.button_index, "")
	if a == "": return
	if e.is_pressed(): action.emit(a)
	elif a == "horn": action.emit("horn_off")
func release() -> void: for k in touch: touch[k] = false; wheel = 0
static func _go(a: float, b: float, up: float, dn: float, dt: float) -> float: return move_toward(a, b, (up if absf(b) > absf(a) and a * b >= 0 else dn) * dt)
func tick(dt: float) -> void:
	if auto.is_valid(): auto.call(self, dt); return
	if not enabled: throttle = 0; steer = 0; hand = false; return
	var K := func(a: int, b: int) -> bool: return Input.is_physical_key_pressed(a) or Input.is_physical_key_pressed(b)
	var st := float(touch.left or K.call(KEY_LEFT, KEY_A)) - float(touch.right or K.call(KEY_RIGHT, KEY_D)); var th := float(touch.gas or K.call(KEY_UP, KEY_W)); var br := float(touch.brake or K.call(KEY_DOWN, KEY_S)); var hb: bool = touch.hand or Input.is_physical_key_pressed(KEY_SPACE); var direct := false
	if use_wheel and absf(wheel) > 0.01 and st == 0: st = -wheel; direct = true
	for j in Input.get_connected_joypads():
		var ax := Input.get_joy_axis(j, JOY_AXIS_LEFT_X); if absf(ax) > 0.09: st = -signf(ax) * pow((absf(ax) - 0.09) / 0.91, 1.5); direct = true
		th = maxf(th, Input.get_joy_axis(j, JOY_AXIS_TRIGGER_RIGHT)); br = maxf(br, Input.get_joy_axis(j, JOY_AXIS_TRIGGER_LEFT)); hb = hb or Input.is_joy_button_pressed(j, JOY_BUTTON_A) or Input.is_joy_button_pressed(j, JOY_BUTTON_RIGHT_SHOULDER); break
	steer = steer + (st - steer) * minf(1, dt * 16) if direct else _go(steer, st, 4.2, 7.5, dt); throttle = _go(throttle, th, 5, 10, dt); brake = _go(brake, br, 5.5, 12, dt); hand = hb
