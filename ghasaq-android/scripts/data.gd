class_name Data
## Every number of the game that is not geometry: cars, paints, missions, quality levels, skies.
const PAINTS := [{"id": "red", "name": "أحمر ناري", "hex": "b30d12", "metal": 0.45}, {"id": "yellow", "name": "أصفر كهرماني", "hex": "e8a400", "metal": 0.35}, {"id": "blue", "name": "أزرق ليلي", "hex": "0b3fa8", "metal": 0.6}, {"id": "green", "name": "أخضر سباقات", "hex": "0c5a34", "metal": 0.55}, {"id": "black", "name": "أسود لامع", "hex": "0b0c0f", "metal": 0.5}, {"id": "white", "name": "أبيض لؤلؤي", "hex": "e9e6df", "metal": 0.3}]
## Lengths in metres, mass in kg, torque in Nm. Box: half width, bottom, top, rear, front, roof half width, roof rear, roof front.
const CARS := [
	{ "id": "hatch", "tail": [0.58, 0.82, -1.7], "name": "KESTREL GT-R", "klass": "B", "price": 0, "mass": 1210, "torque": [[1000, 190], [2200, 330], [4500, 345], [6200, 300], [7200, 230]], "redline": 7000, "idle": 900, "gears": [3.5, 2.2, 1.55, 1.18, 0.94, 0.78], "final": 4.05, "reverse": 3.4, "drive": 1, "brake": 5200, "bias": 0.64, "mu": 1.2, "muRear": 1.2, "cda": 0.7, "down": 0.5, "com": 0.46, "spring": 34, "damp": 3.3, "travel": 0.17, "arb": 14, "steer": 0.62, "box": [0.8, 0.24, 0.86, -1.86, 1.84, 0.56, -1.6, 0.35], "hood": [0, 1.15, 1.0], "eye": [0.36, 1.18, -0.28], "exhaust": [-0.45, 0.28, -1.86], "eng": { "base": 1, "growl": 0.35 } },
	{ "id": "coupe", "tail": [0.6, 0.74, -2.3], "name": "VANTA 77", "klass": "A", "price": 2500, "mass": 1420, "torque": [[1000, 330], [2500, 470], [4500, 500], [6000, 450], [7000, 350]], "redline": 6800, "idle": 780, "gears": [3.1, 2.05, 1.5, 1.15, 0.92, 0.75], "final": 3.7, "reverse": 3.1, "drive": 0, "brake": 6200, "bias": 0.6, "mu": 1.24, "muRear": 1.2, "cda": 0.68, "down": 0.8, "com": 0.43, "spring": 33, "damp": 3.3, "travel": 0.16, "arb": 16, "steer": 0.62, "box": [0.84, 0.23, 0.82, -2.28, 2.2, 0.55, -1.45, 0.3], "hood": [0, 1.1, 1.0], "eye": [0.36, 1.06, -0.38], "exhaust": [-0.5, 0.28, -2.28], "eng": { "base": 0.82, "growl": 0.8 } },
	{ "id": "suv", "tail": [0.65, 1.09, -2.16], "name": "DUNE RANGER", "klass": "B", "price": 4000, "mass": 1930, "torque": [[1000, 400], [2200, 620], [4000, 610], [5200, 520], [6000, 400]], "redline": 5900, "idle": 720, "gears": [3.7, 2.35, 1.6, 1.2, 0.95, 0.78], "final": 3.8, "reverse": 3.5, "drive": 0.5, "brake": 7600, "bias": 0.6, "mu": 1.12, "muRear": 1.12, "cda": 1.05, "down": 0.3, "com": 0.6, "spring": 26, "damp": 3.0, "travel": 0.24, "arb": 20, "steer": 0.6, "box": [0.86, 0.38, 1.1, -2.2, 2.2, 0.62, -2.1, 0.35], "hood": [0, 1.52, 1.0], "eye": [0.39, 1.57, -0.28], "exhaust": [-0.55, 0.42, -2.2], "eng": { "base": 0.7, "growl": 1 } },
	{ "id": "super", "tail": [0.48, 0.96, -1.67], "name": "AZURE ONE", "klass": "S", "price": 9000, "mass": 1390, "torque": [[1000, 430], [3000, 640], [5500, 720], [7500, 690], [8500, 540]], "redline": 8400, "idle": 950, "gears": [3.15, 2.2, 1.68, 1.33, 1.08, 0.88, 0.72], "final": 3.9, "reverse": 3.2, "drive": 0.35, "brake": 8000, "bias": 0.58, "mu": 1.4, "muRear": 1.42, "cda": 0.62, "down": 1.9, "com": 0.36, "spring": 44, "damp": 4.2, "travel": 0.12, "arb": 26, "steer": 0.55, "box": [0.98, 0.2, 0.72, -2.0, 2.26, 0.55, -1.2, 0.7], "hood": [0, 0.98, 1.25], "eye": [0, 0.98, 0.2], "exhaust": [-0.4, 0.45, -2.05], "eng": { "base": 1.22, "growl": 0.5 } },
]
## Node coordinates are grid crossings (column, row) from the north-west.
const MISSIONS := [
	{"id": "dusk", "kind": "race", "name": "سباق الغروب", "desc": "لفّة حول قلب المدينة ثم الكورنيش. اعبر كل نقطة قبل انتهاء الوقت.", "nodes": [[3, 3], [3, 4], [3, 5], [3, 6], [2, 6], [1, 6], [1, 5], [1, 4], [1, 3], [2, 3], [3, 3]], "gold": 78.0, "silver": 95.0, "bronze": 125.0, "reward": 900},
	{"id": "heights", "kind": "race", "name": "منعطفات التلال", "desc": "شوارع الحي السكني المتعرجة. الدقة أهم من السرعة.", "nodes": [[3, 2], [3, 1], [2, 1], [2, 0], [3, 0], [4, 0], [4, 1], [5, 1], [5, 2], [4, 2], [3, 2]], "gold": 82.0, "silver": 100.0, "bronze": 130.0, "reward": 1000},
	{"id": "radar", "kind": "speed", "name": "رادار الكورنيش", "desc": "ثلاثة رادارات على الطريق الساحلي. مجموع سرعاتك هو النتيجة.", "nodes": [[6, 6], [5, 6], [3, 6], [1, 6]], "gold": 420.0, "silver": 350.0, "bronze": 270.0, "reward": 1100, "time": 75.0},
	{"id": "smoke", "kind": "drift", "name": "ليلة الدخان", "desc": "اجمع نقاط الانجراف خلال 60 ثانية. زاوية أكبر وسرعة أعلى تعني نقاطاً أكثر.", "nodes": [[3, 4]], "gold": 9000.0, "silver": 5000.0, "bronze": 2200.0, "reward": 1200, "time": 60.0},
]
const QUALITY := {
	"high": {"shadow": 4096, "splits": 4, "shadow_far": 150.0, "reflect": 0.5, "msaa": 2, "rain": 9000, "far": 900.0, "lod": 1.0, "traffic": 34, "people": 60, "particles": 420, "coat": 1.0, "scale": 1.0, "probe": true, "bloom": true, "ao": true},
	"medium": {"shadow": 2048, "splits": 2, "shadow_far": 95.0, "reflect": 0.35, "msaa": 2, "rain": 5000, "far": 700.0, "lod": 0.7, "traffic": 24, "people": 36, "particles": 260, "coat": 1.0, "scale": 0.85, "probe": true, "bloom": true},
	"low": {"shadow": 1024, "splits": 1, "shadow_far": 55.0, "reflect": 0.22, "msaa": 0, "rain": 2200, "far": 480.0, "lod": 0.6, "traffic": 14, "people": 18, "particles": 130, "coat": 0.0, "scale": 0.75, "probe": false, "bloom": false},
}
const SKY := {
	"sunset": {"sun": Color(1, 0.5, 0.27), "k": 3.6, "amb": Vector3(0.5, 0.41, 0.54), "fog": Vector3(0.62, 0.36, 0.47), "fog_sun": Vector3(1.2, 0.56, 0.34), "fog_k": 0.00022, "lamp": 1.5, "win": 0.75, "night": 0.3, "el": 11.0, "env": 0.85, "exposure": 0.92, "disc": Vector3(30, 11, 3.5), "sat": 1.12, "gain": 1.0},
	"night": {"sun": Color(0.42, 0.55, 1), "k": 0.32, "amb": Vector3(0.066, 0.076, 0.13), "fog": Vector3(0.045, 0.036, 0.06), "fog_sun": Vector3(0.07, 0.06, 0.09), "fog_k": 0.0003, "lamp": 3.0, "win": 1.25, "night": 1.0, "el": 38.0, "env": 0.8, "exposure": 1.15, "disc": Vector3(2, 2.2, 2.8), "sat": 1.0, "gain": 0.9},
	"day": {"sun": Color(1, 0.93, 0.82), "k": 4.2, "amb": Vector3(0.52, 0.6, 0.74), "fog": Vector3(0.6, 0.7, 0.84), "fog_sun": Vector3(1.1, 1.02, 0.9), "fog_k": 0.00012, "lamp": 0.0, "win": 0.05, "night": 0.0, "el": 48.0, "env": 0.95, "exposure": 0.98, "disc": Vector3(40, 36, 30), "sat": 1.1, "gain": 1.0},
}
## The light of each sky on a matt surface, reduced to nine colours.
const SH := {
	"sunset": [Vector3(0.63269, 0.28558, 0.4338), Vector3(0.19339, 0.15059, 0.32088), Vector3(0.69455, 0.25155, 0.19342), Vector3(0.00918, -0.00387, -0.04305), Vector3(0.00752, 0.00126, -0.01253), Vector3(0.09599, 0.05184, 0.0699), Vector3(0.1629, 0.05339, 0.03126), Vector3(0.0495, 0.00805, -0.0103), Vector3(0.06456, 0.00915, -0.01075)],
	"night": [Vector3(0.03358, 0.03192, 0.0507), Vector3(0.00373, 0.0097, 0.019), Vector3(0.01714, 0.02159, 0.03722), Vector3(0.0031, 0.0039, 0.00673), Vector3(0.00082, 0.00103, 0.00178), Vector3(0.00405, 0.0051, 0.00884), Vector3(0.00479, 0.00551, 0.00926), Vector3(0.00403, 0.00507, 0.00874), Vector3(0.00291, 0.00211, 0.00298)],
	"day": [Vector3(0.36377, 0.42523, 0.61581), Vector3(0.29097, 0.33639, 0.48757), Vector3(0.18365, 0.22132, 0.30637), Vector3(0.04173, 0.05343, 0.08021), Vector3(0.02835, 0.0364, 0.05597), Vector3(0.13402, 0.15562, 0.21449), Vector3(0.01556, 0.01921, 0.02697), Vector3(0.01166, 0.0199, 0.03814), Vector3(-0.03406, -0.034, -0.04131)],
}
static func car(id: String) -> Dictionary:
	for c in CARS: if c.id == id: return c
	return CARS[0]
static func paint(id: String) -> Dictionary:
	for p in PAINTS: if p.id == id: return p
	return PAINTS[0]
static func power(c: Dictionary) -> int:
	var best := 0.0
	for t in c.torque: best = maxf(best, t[0] * t[1] / 9549.0)
	return roundi(best * 1.341)
static func medal_of(m: Dictionary) -> int:
	if not Store.data.best.has(m.id): return 0
	return medal_for(m, float(Store.data.best[m.id]))
static func medal_for(m: Dictionary, v: float) -> int:
	var i := 3
	for k in ["gold", "silver", "bronze"]:
		if (v <= m[k]) if m.kind == "race" else (v >= m[k]): return i
		i -= 1
	return 0
static func clock(s: float) -> String: return "%d:%04.1f" % [int(s) / 60, fmod(s, 60.0)] if is_finite(s) else "—"
static func num(n: float) -> String:
	var s := str(roundi(n)); var o := ""
	for i in s.length(): o += ("," if i and (s.length() - i) % 3 == 0 and s[i - 1] != "-" else "") + s[i]
	return o
