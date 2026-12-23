#pragma once
#include "city.h"
#include <godot_cpp/classes/rigid_body3d.hpp>
#include <godot_cpp/classes/physics_direct_body_state3d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>
namespace ghasaq {
struct Wheel { Vector3 at, hit; float r = 0.3f, w = 0, spin = 0, comp = 0, load = 0, slip = 0, ratio = 0, steer = 0; bool front = false, ground = false, grass = false; };
/** Raycast car: four sprung wheels, combined-slip tyres, torque curve, automatic box, driver aids that keep drifts catchable. */
class RaceCar : public RigidBody3D {
	GDCLASS(RaceCar, RigidBody3D)
	City *city = nullptr; Wheel wh[4]; Ref<PhysicsRayQueryParameters3D> ray; Vector3 pv, inertia; float hold = 0;
	std::vector<Vector2> torque; std::vector<float> gears; Array hits;
	float m_redline = 7000, m_idle = 900, m_final = 4, m_reverse = 3.4f, m_drive = 1, m_brake = 5200, m_bias = 0.6f, m_mu = 1.2f, m_muR = 1.2f, m_cda = 0.7f, m_down = 0.5f, m_com = 0.46f, m_spring = 34, m_damp = 3.3f, m_travel = 0.17f, m_arb = 14, m_steer = 0.62f;
	float curve(float r) const;
	float stiff() const { return m_spring * float(get_mass()) / 1.25f; }
protected:
	static void _bind_methods();
public:
	float rpm = 900, shift = 0, steer = 0, wet = 0, speed = 0, fwd = 0, drift = 0, air = 0, throttle = 0; int gear = 1; bool braking = false, reversing = false, limiter = false; Vector2 gforce;
	void configure(Object *p_city, const Dictionary &spec, const Array &wheels);
	void reset_pose(float x, float z, float yaw, float y);
	void drive(float dt, float thr, float brk, float st, bool hb);
	void _integrate_forces(PhysicsDirectBodyState3D *state) override;
	Array take_hits() { Array h = hits; hits = Array(); return h; }
	float yaw() const { const Vector3 f = get_global_basis().get_column(2); return Math::atan2(f.x, f.z); }
	float upright() const { return get_global_basis().get_column(1).y; }
	float sag() const { return float(get_mass()) * 9.81f / 4 / stiff(); }
	float slip() const { float s = 0; for (const Wheel &w : wh) if (w.ground) s = MAX(s, w.slip); return s; }
	float wheel_lift(int i) const { return wh[i].at.y + MIN(m_travel, wh[i].comp) - sag(); }
	float wheel_spin(int i) const { return Math::fmod(wh[i].spin, float(6.2831853f)); }
	float wheel_steer(int i) const { return wh[i].steer; }
	float wheel_slip(int i) const { return wh[i].ground ? wh[i].slip : 0; }
	bool wheel_ground(int i) const { return wh[i].ground; }
	bool wheel_grass(int i) const { return wh[i].grass; }
	Vector3 wheel_hit(int i) const { return wh[i].hit; }
	float get_rpm() const { return rpm; } float get_speed() const { return speed; } float get_fwd() const { return fwd; } float get_drift() const { return drift; } int get_gear() const { return gear; } float get_steer() const { return steer; } float get_throttle() const { return throttle; } bool get_braking() const { return braking; } bool get_reversing() const { return reversing; } bool get_limiter() const { return limiter; } Vector2 get_gforce() const { return gforce; } void set_wet(float v) { wet = v; } float get_wet() const { return wet; }
};
} // namespace ghasaq
