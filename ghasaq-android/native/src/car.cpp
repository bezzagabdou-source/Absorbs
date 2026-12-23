#include "car.h"
#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/physics_server3d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <map>
using namespace ghasaq;
using namespace godot;
static const float G0 = 9.81f;

void RaceCar::configure(Object *p_city, const Dictionary &s, const Array &w) {
	city = Object::cast_to<City>(p_city); const Array tq = s["torque"], gr = s["gears"], bx = s["box"]; torque.clear(); gears.clear(); for (int i = 0; i < tq.size(); i++) { const Array t = tq[i]; torque.push_back(Vector2(t[0], t[1])); } for (int i = 0; i < gr.size(); i++) gears.push_back(gr[i]);
	auto g = [&](const char *k) { return float(double(s[k])); }; m_redline = g("redline"); m_idle = g("idle"); m_final = g("final"); m_reverse = g("reverse"); m_drive = g("drive"); m_brake = g("brake"); m_bias = g("bias"); m_mu = g("mu"); m_muR = g("muRear"); m_cda = g("cda"); m_down = g("down"); m_com = g("com"); m_spring = g("spring"); m_damp = g("damp"); m_travel = g("travel"); m_arb = g("arb"); m_steer = g("steer"); const float M = g("mass");
	const float hx = bx[0], L = float(bx[4]) - float(bx[3]), W = hx * 2, H = 1.35f; inertia = Vector3(M / 12 * (L * L + H * H) * 1.05f, M / 12 * (L * L + W * W) * 1.02f, M / 12 * (W * W + H * H) * 1.25f);
	set_mass(M); set_center_of_mass_mode(CENTER_OF_MASS_MODE_CUSTOM); set_center_of_mass(Vector3(0, m_com, 0)); set_inertia(inertia); set_can_sleep(false); set_use_continuous_collision_detection(true); set_linear_damp_mode(DAMP_MODE_REPLACE); set_linear_damp(0); set_angular_damp_mode(DAMP_MODE_REPLACE); set_angular_damp(0.15); set_contact_monitor(true); set_max_contacts_reported(8); set_collision_layer(4); set_collision_mask(1 | 2 | 8 | 16);
	for (int i = 0; i < 4; i++) { const Array q = w[i]; wh[i] = Wheel(); wh[i].at = Vector3(q[0], q[1], q[2]); wh[i].r = q[3]; wh[i].front = i < 2; } ray.instantiate(); ray->set_collision_mask(1); ray->set_hit_from_inside(false); rpm = m_idle;
}
void RaceCar::reset_pose(float x, float z, float yw, float y) {
	const Transform3D t(Basis(Vector3(0, 1, 0), yw), Vector3(x, y, z)); set_global_transform(t); PhysicsServer3D *ps = PhysicsServer3D::get_singleton(); ps->body_set_state(get_rid(), PhysicsServer3D::BODY_STATE_TRANSFORM, t); set_linear_velocity(Vector3()); set_angular_velocity(Vector3()); for (Wheel &w : wh) { w.w = 0; w.comp = 0; w.slip = 0; } gear = 1; shift = steer = air = hold = drift = 0; pv = Vector3(); gforce = Vector2(); reset_physics_interpolation();
}
float RaceCar::curve(float r) const { if (r <= torque[0].x) return torque[0].y; for (size_t i = 1; i < torque.size(); i++) if (r < torque[i].x) return torque[i - 1].y + (torque[i].y - torque[i - 1].y) * (r - torque[i - 1].x) / (torque[i].x - torque[i - 1].x); return torque.back().y * 0.8f; }

void RaceCar::drive(float dt, float in_thr, float in_brk, float in_steer, bool hb) {
	const Transform3D T0 = get_global_transform(); const Vector3 t = T0.origin; Vector3 v = get_linear_velocity(); const Vector3 av = get_angular_velocity(); const Vector3 X = T0.basis.get_column(0), U = T0.basis.get_column(1), F = T0.basis.get_column(2); const float M = get_mass();
	const float vf = v.dot(F), vs = v.dot(X), sp = Math::sqrt(v.x * v.x + v.z * v.z); speed = sp; fwd = vf; const float beta = sp > 4 ? Math::atan2(vs, Math::abs(vf)) : 0; // + when sliding to the left (+X is left)
	const float gk = MIN(1.f, dt * 8); gforce.x += (((v.x - pv.x) * X.x + (v.z - pv.z) * X.z) / dt - gforce.x) * gk; gforce.y += (((v.x - pv.x) * F.x + (v.z - pv.z) * F.z) / dt - gforce.y) * gk; pv = v;
	// ---- driver: the brake pedal doubles as reverse once stopped
	float thr = in_thr, brk = in_brk; if (gear == -1) { SWAP(thr, brk); if (brk > 0.05f && vf > -0.8f) { gear = 1; thr = brk; brk = 0; } } else if (brk > 0.05f && thr < 0.05f && vf < 0.6f) { hold += dt; if (hold > 0.12f) { gear = -1; hold = 0; thr = brk; brk = 0; } } else hold = 0;
	const bool idle = thr < 0.02f && brk < 0.02f && sp < 0.7f; reversing = gear == -1; braking = brk > 0.03f; throttle = thr;
	// ---- steering: less lock with speed, plus counter-steer help while sliding
	const float lim = m_steer / (1 + Math::pow(sp / 21, 1.55f)), slide = clampf((Math::abs(beta) - 0.1f) / 0.3f, 0, 1); float target = clampf(in_steer, -1, 1) * lim; if (vf > 5) target = clampf(target + beta * 0.72f * slide, -m_steer, m_steer); const float rate = (Math::abs(target) < Math::abs(steer) ? 5.2f : 3.4f) * dt * (0.55f + 0.45f / (1 + sp / 30)); steer += clampf(target - steer, -rate, rate);
	// ---- suspension
	int grounded = 0; const float sg = sag(), k = stiff(), wheelM = M / 4; float comp[4]; PhysicsDirectSpaceState3D *space = get_world_3d()->get_direct_space_state();
	for (int i = 0; i < 4; i++) { Wheel &w = wh[i]; const float top = m_travel + w.r, prev = w.comp; const Vector3 o = t + T0.basis.xform(w.at + Vector3(0, m_travel, 0)); bool hit = false; if (U.y > 0.2f) { ray->set_from(o); ray->set_to(o - U * (top + 0.1f)); const Dictionary h = space->intersect_ray(ray); if (!h.is_empty()) { w.hit = h["position"]; const float d = w.hit.distance_to(o); w.comp = clampf(top - d + sg, 0, m_travel + sg); w.ground = w.comp > 0; grounded++; hit = true; } } if (!hit) { w.comp = MAX(0.f, w.comp - dt * 2.5f); w.ground = false; } comp[i] = clampf((w.comp - prev) / dt, -2.4f, 2.4f); }
	air = grounded >= 2 ? 0 : air + dt; const float aero = 0.5f * 1.2f * sp * sp;
	// ---- engine and automatic box
	float wAvg = 0, radius = wh[0].r; int nd = 0; for (const Wheel &w : wh) if ((w.front ? m_drive : 1 - m_drive) > 0) { if (!nd) radius = w.r; wAvg += w.w; nd++; } wAvg /= MAX(1, nd);
	const float ratio = (gear == -1 ? -m_reverse : gears[gear - 1]) * m_final, shaft = wAvg * ratio * 9.549f, slipRpm = m_idle + (thr > 0.02f ? 2100 * thr : 0), tgt = MAX(shaft, gear == 1 || gear == -1 ? slipRpm : m_idle); rpm += (clampf(tgt, m_idle, m_redline + 250) - rpm) * MIN(1.f, dt * (shift > 0 ? 9 : 22)); limiter = rpm > m_redline;
	if (shift > 0) shift -= dt; else if (gear > 0 && grounded > 1) { const float road = Math::abs(vf) / radius * 9.549f * m_final, upAt = m_redline * (0.6f + 0.37f * thr), downAt = m_redline * (0.3f + 0.24f * thr); if (road * gears[gear - 1] > upAt && gear < int(gears.size()) && Math::abs(beta) < 0.6f && !hb) { gear++; shift = 0.17f; } else if (gear > 1 && road * gears[gear - 1] < downAt && road * gears[gear - 2] < m_redline * 0.86f) { gear--; shift = 0.12f; } }
	float eng = shift > 0 || shaft > m_redline + 120 ? 0 : thr * curve(rpm); if (thr < 0.05f && Math::abs(vf) > 1.5f) eng = -28 - rpm * 0.006f; const float axleT = eng * ratio * 0.9f * (eng < 0 ? SIGN(vf) * SIGN(ratio) : 1);
	// ---- tyres
	const Vector3 c0 = T0.basis.xform(Vector3(0, m_com, 0)); bool lawn = false;
	for (int i = 0; i < 4; i++) {
		Wheel &w = wh[i]; const Wheel &other = wh[i ^ 1]; const float roll = (w.comp - other.comp) * m_arb * M * 0.35f; float N = 0; if (w.ground) { const float c = comp[i] * (comp[i] > 0 ? 0.8f : 1.1f) * m_damp * wheelM; N = MAX(0.f, k * w.comp + c + roll); if (w.comp > m_travel * 0.8f + sg) N += (w.comp - m_travel * 0.8f - sg) * k * 4; N += aero * m_down / 4; N = MIN(N, M * G0 * 2.6f); } w.load = N;
		const float share = (w.front ? m_drive : 1 - m_drive) / 2, dw = other.w - w.w; float T = axleT * share; if (share > 0) { const float lock = Math::abs(T) * 0.45f + 60; T += clampf(dw * 90, -lock, lock); }
		float B = brk * m_brake * (w.front ? m_bias : 1 - m_bias) * 0.5f; if (idle) B = m_brake * 0.25f; if (hb && !w.front) B = 5200; B += w.grass ? 30 : 9; w.steer = w.front ? steer * (1 + ((steer > 0) == (w.at.x > 0) ? 0.08f : -0.06f)) : 0; const float in = 1.35f + (share > 0 && shift <= 0 ? MIN(4.f, ratio * ratio * 0.0045f) : 0);
		if (!w.ground || N < 1) { w.w += T / in * dt; const float dB = B * dt / in; w.w = Math::abs(w.w) < dB ? 0 : w.w - SIGN(w.w) * dB; w.w = clampf(w.w, -120, 260); w.slip *= 0.9f; w.spin += w.w * dt; w.ratio = 0; continue; }
		const float cs = Math::cos(w.steer), sn = Math::sin(w.steer); float fx = F.x * cs + X.x * sn, fz = F.z * cs + X.z * sn; const float m = MAX(1e-4f, Math::sqrt(fx * fx + fz * fz)); fx /= m; fz /= m; const float lx = fz, lz = -fx; // lateral axis = left
		const Vector3 r = w.hit - t - c0; const float px = v.x + av.y * r.z - av.z * r.y, pz = v.z + av.x * r.y - av.y * r.x, vl = px * fx + pz * fz, va = px * lx + pz * lz;
		w.grass = city && city->is_grass(w.hit.x, w.hit.z); lawn |= w.grass; float mu = (w.front ? m_mu : m_muR) * (1 - 0.24f * wet) * (w.grass ? 0.62f : 1) * (1 - 0.09f * clampf(N / (M * G0 * 0.25f) - 1, -1, 1.5f)); if (hb && !w.front) mu *= 0.7f;
		const float den = MAX(Math::abs(vl), 3.2f), Cx = 13, Cy = w.front ? 10.5f : 12; auto solve = [&](float om) { const float ax = Cx * ((om * w.r - vl) / den) / mu, ay = Cy * (-va / den) / mu, a = Math::sqrt(ax * ax + ay * ay); if (a < 1e-6f) return Vector3(); const float q = a * 0.92f, f = Math::sin(1.42f * Math::atan(q - 0.12f * (q - Math::atan(q)))) * mu * N; return Vector3(f * ax / a, f * ay / a, a); };
		// driver aids: traction control on power, anti-lock on the foot brake
		const float sr = (w.w * w.r - vl) / den; if (T * SIGN(ratio) > 0 && share > 0) T *= clampf(1 - (Math::abs(sr) - (0.13f + 0.3f * slide)) * 7, 0.12f, 1); if (!hb && !idle && brk > 0 && sp > 3 && Math::abs(sr) > 0.13f) B *= clampf(1 - (Math::abs(sr) - 0.13f) * 8, 0.1f, 1);
		const float f0 = solve(w.w).x, f1 = solve(w.w + 0.4f).x, D = MAX(0.f, (f1 - f0) / 0.4f) * w.r, Ie = in + dt * D * w.r; float om = w.w + dt * (T - f0 * w.r) / Ie; const float dB = B * dt / Ie; if (idle || (hb && !w.front) || B > 1) om = Math::abs(om) <= dB ? 0 : om - SIGN(om) * dB; w.w = clampf(om, -140, 280);
		const Vector3 S = solve(w.w); w.ratio = (w.w * w.r - vl) / den; w.slip = clampf((S.z - 1.6f) / 4, 0, 1) * clampf(sp / 5 + Math::abs(w.w * w.r - vl) / 6, 0, 1); w.spin += w.w * dt;
		// the lateral force acts a little above the ground, which tames roll without hiding it
		const float hgt = 0.42f * m_com; const Vector3 at = w.hit - t; apply_impulse(Vector3(fx * S.x, 0, fz * S.x) * dt, at + Vector3(0, hgt * 0.6f, 0)); apply_impulse(Vector3(lx * S.y, 0, lz * S.y) * dt, at + Vector3(0, hgt, 0)); apply_impulse(Vector3(U.x * N * 0.25f, N, U.z * N * 0.25f) * dt, at);
	}
	// ---- body forces and stability
	const float drag = 0.5f * 1.2f * m_cda * sp + (lawn ? 90 : 12); apply_central_impulse(Vector3(-v.x, 0, -v.z) * drag * dt);
	if (grounded >= 2) {
		const float yr = av.y; const bool drifting = Math::abs(beta) > 0.16f && vf > 6; drift = drifting ? beta : drift * 0.9f; float q = 0;
		if (drifting) { const float want = in_steer * 1.5f + (thr > 0.3f ? -SIGN(beta) * 0.22f : 0), over = Math::abs(beta) > 0.5f ? (Math::abs(beta) - 0.5f) * 16 * SIGN(beta) : 0; q = (want - yr) * 2.2f + over; if (thr < 0.2f && !hb) q += beta * 2.2f; if (thr > 0.3f && sp > 8) apply_central_impulse(Vector3(F.x, 0, F.z) * M * 1.6f * thr * dt); }
		else { const float wb = wh[0].at.z - wh[2].at.z, cap = 11 / MAX(sp, 4.f), ideal = clampf(vf * Math::tan(steer) / (wb * (1 + (sp / 34) * (sp / 34))), -cap, cap); q = (ideal - yr) * (hb ? 0.2f : 1.7f) * clampf(sp / 8, 0, 1); if (hb && Math::abs(in_steer) > 0.2f && sp > 7) q += in_steer * 3.4f; }
		apply_torque_impulse(Vector3(0, q * inertia.y * dt, 0));
	} else { drift *= 0.9f; apply_torque_impulse(Vector3((-U.z * 5 - av.x * 1.6f) * M, -av.y * 0.5f * M, (U.x * 5 - av.z * 1.6f) * M) * dt); }
	// anti-rollover: beyond 14 degrees of lean the shell is pushed back over its wheels
	const float lean = Math::sqrt(U.x * U.x + U.z * U.z); if (lean > 0.24f) { const float kx = -U.z / lean, kz = U.x / lean, tq = MIN(1.2f, (lean - 0.24f) * 4 + (U.y < 0.3f ? 0.6f : 0)) * 16 * M, r = av.x * kx + av.z * kz; apply_torque_impulse(Vector3(kx, 0, kz) * (tq - r * 2.5f * M) * dt); }
}
void RaceCar::_integrate_forces(PhysicsDirectBodyState3D *st) {
	// hard limits: nothing may launch the car or spin it like a top
	Vector3 v = st->get_linear_velocity(); if (v.y > 4) { v.y = 4; st->set_linear_velocity(v); } const Vector3 a = st->get_angular_velocity(); if (a.length() > 6) st->set_angular_velocity(a.normalized() * 6);
	struct Hit { Vector3 j, at; uint32_t layer = 0; }; std::map<uint64_t, Hit> by; PhysicsServer3D *ps = PhysicsServer3D::get_singleton(); const int n = st->get_contact_count(); for (int i = 0; i < n; i++) { const RID c = st->get_contact_collider(i); const uint32_t layer = ps->body_get_collision_layer(c); if (layer & 1) continue; Hit &h = by[c.get_id()]; h.j += st->get_contact_impulse(i); h.at = st->get_contact_collider_position(i); h.layer = layer; }
	const float M = get_mass(), dt = st->get_step(); for (auto &e : by) { const float f = e.second.j.length() / dt / M; if (f < 14 || hits.size() > 12) continue; Array h; h.push_back(f); h.push_back(e.second.at); h.push_back(e.second.layer & 16 ? 1 : e.second.layer & 8 ? 2 : 0); hits.push_back(h); }
}
void RaceCar::_bind_methods() {
#define M(n, ...) ClassDB::bind_method(D_METHOD(#n, ##__VA_ARGS__), &RaceCar::n)
	M(configure, "city", "spec", "wheels"); M(reset_pose, "x", "z", "yaw", "y"); M(drive, "dt", "throttle", "brake", "steer", "handbrake"); M(take_hits); M(yaw); M(upright); M(sag); M(slip); M(wheel_lift, "i"); M(wheel_spin, "i"); M(wheel_steer, "i"); M(wheel_slip, "i"); M(wheel_ground, "i"); M(wheel_grass, "i"); M(wheel_hit, "i"); M(get_rpm); M(get_speed); M(get_fwd); M(get_drift); M(get_gear); M(get_steer); M(get_throttle); M(get_braking); M(get_reversing); M(get_limiter); M(get_gforce); M(set_wet, "v"); M(get_wet);
#undef M
}
