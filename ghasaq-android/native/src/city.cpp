#include "city.h"
#include <godot_cpp/classes/box_shape3d.hpp>
#include <godot_cpp/classes/physics_server3d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <map>
#include <cstring>
using namespace ghasaq;
using namespace godot;

OnLine ghasaq::point_at(const Line &l, float d) {
	for (size_t i = 1; i < l.size(); i++) { const Vector2 e = l[i] - l[i - 1]; const float s = e.length(); if (d <= s || i == l.size() - 1) return { l[i - 1] + e * (s > 0 ? d / s : 0), s > 0 ? e / s : Vector2(1, 0) }; d -= s; }
	return { l.empty() ? Vector2() : l[0], Vector2(1, 0) };
}
float ghasaq::length_of(const Line &l) { float s = 0; for (size_t i = 1; i < l.size(); i++) s += l[i].distance_to(l[i - 1]); return s; }
bool ghasaq::inside(const Line &l, float x, float z) { bool c = false; for (size_t i = 0, j = l.size() - 1; i < l.size(); j = i++) if ((l[i].y > z) != (l[j].y > z) && x < (l[j].x - l[i].x) * (z - l[i].y) / (l[j].y - l[i].y) + l[i].x) c = !c; return c; }

static Line line_of(const Variant &v) { const PackedFloat32Array a = v; Line l(a.size() / 2); for (size_t i = 0; i < l.size(); i++) l[i] = Vector2(a[i * 2], a[i * 2 + 1]); return l; }

void City::setup(const Dictionary &d) {
	const Array ns = d["nodes"]; for (int i = 0; i < ns.size(); i++) { const Array n = ns[i]; nodes.push_back({ Vector2(n[0], n[1]), int(n[2]) != 0, int(n[3]) }); }
	const Array es = d["edges"]; for (int i = 0; i < es.size(); i++) { const Dictionary e = es[i]; edges.push_back({ int(e["a"]), int(e["b"]), int(e["axis"]), int(e["kind"]), float(e["hw"]), float(e["len"]), line_of(e["line"]) }); }
	const Array ls = d["lanes"]; for (int i = 0; i < ls.size(); i++) { const Dictionary l = ls[i]; Lane o{ int(l["e"]), int(l["to"]), float(l["len"]), line_of(l["pts"]), {} }; const Array nx = l["next"]; for (int k = 0; k < nx.size(); k++) { const Dictionary n = nx[k]; o.next.push_back({ int(n["l"]), float(n["t"]), float(n["len"]), line_of(n["p"]) }); } lanes.push_back(o); }
	const Array ws = d["walks"]; for (int i = 0; i < ws.size(); i++) { Line w = line_of(ws[i]); if (length_of(w) > 30) walks.push_back(w); }
	stops = line_of(d["stops"]);
	const Array bs = d["blocks"]; for (int i = 0; i < bs.size(); i++) { const Dictionary b = bs[i]; const int k = b["d"]; if (k != 0 && k != 2) continue; Lawn w; w.loop = line_of(b["inner"]); w.box = Rect2(w.loop[0], Vector2()); for (const Vector2 &p : w.loop) w.box.expand_to(p); lawns.push_back(w); }
	phase.resize(nodes.size());
}
bool City::is_grass(float x, float z) const { for (const Lawn &w : lawns) if (w.box.has_point(Vector2(x, z)) && inside(w.loop, x, z)) return true; return false; }
Dictionary City::nearest_road(float x, float z) const {
	const Vector2 q(x, z); float bd = 1e9; Dictionary o; Vector2 bp, bt; int be = 0;
	for (size_t k = 0; k < edges.size(); k++) { const Line &l = edges[k].line; for (size_t i = 1; i < l.size(); i++) { const Vector2 e = l[i] - l[i - 1]; const float l2 = e.length_squared(); if (l2 <= 0) continue; const float u = clampf((q - l[i - 1]).dot(e) / l2, 0, 1); const Vector2 p = l[i - 1] + e * u; const float dd = p.distance_to(q); if (dd < bd) { bd = dd; bp = p; bt = e / Math::sqrt(l2); be = int(k); } } }
	o["p"] = bp; o["t"] = bt; o["d"] = bd; o["edge"] = be; return o;
}
void City::tick_signals(float dt) {
	clock += dt; const float C = 31; for (size_t i = 0; i < nodes.size(); i++) { if (!nodes[i].signal) continue; const float t = Math::fmod(clock + Math::fmod(float(i) * 7.3f, C), C), u = Math::fmod(t, 15.5f); phase[i] = { t < 15.5f ? 0 : 1, u > 11 && u < 14, u >= 14 }; }
}
int City::signal_state(int n, int axis) const { const Phase &p = phase[n]; if (p.g != axis || p.red) return 0; return p.y ? 1 : 2; }

void City::build_walls(const PackedFloat32Array &sol, const PackedByteArray &kerbs, const PackedFloat32Array &wall) {
	PhysicsServer3D *ps = PhysicsServer3D::get_singleton(); const RID space = get_world_3d()->get_space();
	auto body = [&](uint32_t layer, float friction) { RID b = ps->body_create(); ps->body_set_mode(b, PhysicsServer3D::BODY_MODE_STATIC); ps->body_set_collision_layer(b, layer); ps->body_set_collision_mask(b, 0); ps->body_set_param(b, PhysicsServer3D::BODY_PARAM_FRICTION, friction); bodies.push_back(b); return b; };
	auto keep = [&](RID s) { shapes.push_back(s); return s; };
	auto turn = [](float ry, float x, float y, float z) { return Transform3D(Basis(Vector3(0, 1, 0), ry), Vector3(x, y, z)); };
	RID ground = body(1, 0.7); { RID s = keep(ps->box_shape_create()); ps->shape_set_data(s, Vector3(900, 5, 900)); ps->body_add_shape(ground, s, Transform3D(Basis(), Vector3(0, -5, 0))); }
	{ PackedVector3Array f; f.resize(kerbs.size() / 12); std::memcpy((void *)f.ptrw(), kerbs.ptr(), f.size() * 12); RID s = keep(ps->concave_polygon_shape_create()); Dictionary d; d["faces"] = f; d["backface_collision"] = true; ps->shape_set_data(s, d); RID b = body(1, 0.7); ps->body_add_shape(b, s); ps->body_set_space(b, space); }
	ps->body_set_space(ground, space);
	// one body per 90 m of city: the broad phase skips whole streets at once
	std::map<int, RID> cell; for (int i = 0; i + 6 < sol.size(); i += 7) { const float x = sol[i], z = sol[i + 1], ry = sol[i + 2], hx = sol[i + 3], hz = sol[i + 4], h = sol[i + 5]; const bool pole = int(sol[i + 6]) == 1; const int key = int((x + 900) / 90) * 64 + int((z + 900) / 90); auto it = cell.find(key); if (it == cell.end()) it = cell.emplace(key, body(2, 0.18)).first; RID s; if (pole) { s = keep(ps->cylinder_shape_create()); Dictionary d; d["radius"] = MIN(hx, 0.45f); d["height"] = h; ps->shape_set_data(s, d); } else { s = keep(ps->box_shape_create()); ps->shape_set_data(s, Vector3(hx, h / 2 + 1, hz)); } ps->body_add_shape(it->second, s, turn(ry, x, pole ? h / 2 : h / 2 - 1 + 0.14f, z)); }
	for (auto &c : cell) { ps->body_set_param(c.second, PhysicsServer3D::BODY_PARAM_BOUNCE, 0.1); ps->body_set_space(c.second, space); }
	// second, taller wall behind the outer barriers: the edge of the world can never be crossed
	RID far = body(2, 0.1); const int n = wall.size() / 2; for (int i = 0; i < n; i++) { const int j = (i + 1) % n; const Vector2 a(wall[i * 2], wall[i * 2 + 1]), b(wall[j * 2], wall[j * 2 + 1]), d = b - a; const float m = d.length(); if (m < 0.05) continue; RID s = keep(ps->box_shape_create()); ps->shape_set_data(s, Vector3(m / 2 + 0.4f, 6, 0.5)); ps->body_add_shape(far, s, turn(Math::atan2(-d.y, d.x), (a.x + b.x) / 2, 6, (a.y + b.y) / 2)); } ps->body_set_space(far, space);
}
City::~City() { PhysicsServer3D *ps = PhysicsServer3D::get_singleton(); if (!ps) return; for (const RID &b : bodies) ps->free_rid(b); for (const RID &s : shapes) ps->free_rid(s); }
void City::_bind_methods() {
	ClassDB::bind_method(D_METHOD("setup", "data"), &City::setup); ClassDB::bind_method(D_METHOD("build_walls", "solids", "kerbs", "wall"), &City::build_walls); ClassDB::bind_method(D_METHOD("is_grass", "x", "z"), &City::is_grass); ClassDB::bind_method(D_METHOD("nearest_road", "x", "z"), &City::nearest_road); ClassDB::bind_method(D_METHOD("tick_signals", "dt"), &City::tick_signals); ClassDB::bind_method(D_METHOD("signal_state", "node", "axis"), &City::signal_state);
}

Ref<ArrayMesh> MeshBin::build(const PackedByteArray &data, const Array &surfaces) {
	Ref<ArrayMesh> m; m.instantiate(); const uint8_t *B = data.ptr();
	for (int k = 0; k < surfaces.size(); k++) {
		const Dictionary s = surfaces[k]; const int nv = s["nv"], ni = s["ni"]; Array a; a.resize(Mesh::ARRAY_MAX);
		PackedVector3Array pos, nor; pos.resize(nv); nor.resize(nv); std::memcpy((void *)pos.ptrw(), B + int64_t(s["p"]), size_t(nv) * 12); const int8_t *n = (const int8_t *)(B + int64_t(s["n"])); Vector3 *N = nor.ptrw(); for (int i = 0; i < nv; i++) { Vector3 q(n[i * 4], n[i * 4 + 1], n[i * 4 + 2]); N[i] = q.length_squared() > 0 ? q.normalized() : Vector3(0, 1, 0); }
		a[Mesh::ARRAY_VERTEX] = pos; a[Mesh::ARRAY_NORMAL] = nor;
		if (s.has("u")) { PackedVector2Array uv; uv.resize(nv); std::memcpy((void *)uv.ptrw(), B + int64_t(s["u"]), size_t(nv) * 8); a[Mesh::ARRAY_TEX_UV] = uv; }
		if (s.has("c")) { PackedColorArray c; c.resize(nv); const uint8_t *q = B + int64_t(s["c"]); Color *C = c.ptrw(); for (int i = 0; i < nv; i++) C[i] = Color(q[i * 4] / 255.f, q[i * 4 + 1] / 255.f, q[i * 4 + 2] / 255.f, q[i * 4 + 3] / 255.f); a[Mesh::ARRAY_COLOR] = c; }
		PackedInt32Array ix; ix.resize(ni); int32_t *I = ix.ptrw(); const uint8_t *q = B + int64_t(s["i"]); const bool wide = s["wide"]; auto at = [&](int i) { return wide ? int32_t(((const uint32_t *)q)[i]) : int32_t(((const uint16_t *)q)[i]); };
		for (int i = 0; i + 2 < ni; i += 3) { I[i] = at(i); I[i + 1] = at(i + 2); I[i + 2] = at(i + 1); } // the engine counts the other way round
		a[Mesh::ARRAY_INDEX] = ix; m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a);
	}
	return m;
}
Dictionary MeshBin::person(const PackedByteArray &data, const PackedByteArray &lod, int v, int ni, int f, float ext, int W) {
	const uint8_t *B = data.ptr(); const int16_t *P = (const int16_t *)B; int64_t o = int64_t(v) * 6 * f; const uint16_t *I = (const uint16_t *)(B + o); o += ni * 2; const uint16_t *U = (const uint16_t *)(B + o); o += v * 4; const int8_t *N = (const int8_t *)(B + o); const int rows = (v * f + W - 1) / W; const float k = ext / 32767.f;
	PackedByteArray pd, nd; pd.resize(int64_t(W) * rows * 8); nd.resize(int64_t(W) * rows * 4); std::memset(pd.ptrw(), 0, pd.size()); std::memset(nd.ptrw(), 0, nd.size()); uint16_t *q = (uint16_t *)pd.ptrw(); uint8_t *w = nd.ptrw();
	for (int i = 0; i < v * f; i++) { for (int c = 0; c < 3; c++) { q[i * 4 + c] = Math::make_half_float(P[i * 3 + c] * k); w[i * 4 + c] = uint8_t(int(N[i * 3 + c]) + 128); } q[i * 4 + 3] = 0x3c00; w[i * 4 + 3] = 255; }
	PackedVector3Array pos, nor; PackedVector2Array uv; pos.resize(v); nor.resize(v); uv.resize(v); for (int i = 0; i < v; i++) { pos.set(i, Vector3(P[i * 3], P[i * 3 + 1], P[i * 3 + 2]) * k); const Vector3 n(N[i * 3], N[i * 3 + 1], N[i * 3 + 2]); nor.set(i, n.length_squared() > 0 ? n.normalized() : Vector3(0, 1, 0)); uv.set(i, Vector2(U[i * 2], U[i * 2 + 1]) / 65535.f); }
	auto mesh = [&](const uint16_t *ix, int n) { PackedInt32Array t; t.resize(n); int32_t *T = t.ptrw(); for (int i = 0; i + 2 < n; i += 3) { T[i] = ix[i]; T[i + 1] = ix[i + 2]; T[i + 2] = ix[i + 1]; } Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = pos; a[Mesh::ARRAY_NORMAL] = nor; a[Mesh::ARRAY_TEX_UV] = uv; a[Mesh::ARRAY_INDEX] = t; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); return m; };
	Dictionary d; d["mesh"] = mesh(I, ni); d["lod"] = mesh((const uint16_t *)lod.ptr(), int(lod.size() / 2)); d["pos"] = pd; d["dir"] = nd; d["rows"] = rows; return d;
}
void MeshBin::sprites(const Ref<MultiMesh> &mm, const PackedFloat32Array &l) {
	const int cap = mm->get_instance_count(), n = MIN(cap, int(l.size() / 8)); if (n) { PackedFloat32Array b; b.resize(cap * 16); float *w = b.ptrw(); std::memset(w, 0, size_t(cap) * 64); const float *s = l.ptr(); for (int i = 0; i < n; i++, w += 16, s += 8) { w[0] = s[3]; w[5] = w[10] = 1; w[3] = s[0]; w[7] = s[1]; w[11] = s[2]; for (int c = 0; c < 4; c++) w[12 + c] = s[4 + c]; } mm->set_buffer(b); } mm->set_visible_instance_count(n);
}
void MeshBin::_bind_methods() { ClassDB::bind_static_method("MeshBin", D_METHOD("build", "data", "surfaces"), &MeshBin::build); ClassDB::bind_static_method("MeshBin", D_METHOD("person", "data", "lod", "v", "i", "f", "ext", "wide"), &MeshBin::person); ClassDB::bind_static_method("MeshBin", D_METHOD("sprites", "mm", "list"), &MeshBin::sprites); }

void Motes::setup(const Ref<MultiMesh> &m, int n) { mm = m; list.assign(n, P()); buf.resize(n * 16); }
void Motes::emit_one(int kind, const Vector3 &p, const Vector3 &v, float life) { if (list.empty()) return; at = (at + 1) % list.size(); P &q = list[at]; q.p = p; q.v = v; q.life = q.max = life; q.kind = kind; }
int Motes::update(float dt) {
	float *w = buf.ptrw(); int n = 0; for (size_t i = 0; i < list.size(); i++) { P &q = list[i]; if (q.life <= 0) continue; q.life -= dt; const float t = 1 - MAX(0.f, q.life) / q.max, drag = q.kind == 2 ? 0.4f : q.kind ? 1.6f : 2.4f; q.v *= Math::exp(-drag * dt); q.v.y += (q.kind == 2 ? -9.f : q.kind ? 0.5f : -2.2f) * dt; q.p += q.v * dt; if (q.p.y < 0.03f) { q.p.y = 0.03f; q.v.y *= -0.3f; }
		float *o = w + n++ * 16; std::memset(o, 0, 64); o[0] = q.kind == 2 ? 0.05f : q.kind ? 0.5f + t * 2.6f : 0.16f + t * 1.15f; o[5] = o[10] = 1; o[3] = q.p.x; o[7] = q.p.y; o[11] = q.p.z; o[12] = float(q.kind); o[13] = q.kind == 2 ? 1 - t : (q.kind ? 0.3f : 0.11f) * MIN(1.f, t * 9) * Math::pow(1 - t, 1.4f); o[14] = Math::fmod(float(i) * 0.137f, 1.f); o[15] = float(i % 7) + t * 0.8f; }
	if (n || was) { if (n) mm->set_buffer(buf); mm->set_visible_instance_count(n); } was = n > 0; return n;
}
void Motes::_bind_methods() { ClassDB::bind_method(D_METHOD("setup", "mm", "count"), &Motes::setup); ClassDB::bind_method(D_METHOD("emit_one", "kind", "at", "speed", "life"), &Motes::emit_one); ClassDB::bind_method(D_METHOD("update", "dt"), &Motes::update); }
