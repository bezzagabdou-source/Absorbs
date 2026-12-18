#ifndef SKY_FURY_CORE_H
#define SKY_FURY_CORE_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace godot {

class SkyFuryCore : public RefCounted {
	GDCLASS(SkyFuryCore, RefCounted)

protected:
	static void _bind_methods();

public:
	bool segment_sphere_hit(const Vector3 &a, const Vector3 &b, const Vector3 &center, double radius) const;
	Dictionary resolve_hit(double damage, bool guarding, bool parry, bool dodging, int form) const;
	Dictionary integrate_projectile(const Vector3 &position, const Vector3 &velocity, double delta, double gravity) const;
	Array fracture_chunks(const Vector3 &center, const Vector3 &size, int count, int seed_value) const;
	Vector3 ai_steering(const Vector3 &position, const Vector3 &target, int style, int difficulty) const;
	Vector3 flight_step(const Vector3 &velocity, const Vector2 &input, double delta, bool boost) const;
};

} // namespace godot

#endif // SKY_FURY_CORE_H
