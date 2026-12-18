#include "sky_fury_core.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/core/math.hpp>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace godot {

void SkyFuryCore::_bind_methods() {
	ClassDB::bind_method(D_METHOD("segment_sphere_hit", "a", "b", "center", "radius"), &SkyFuryCore::segment_sphere_hit);
	ClassDB::bind_method(D_METHOD("resolve_hit", "damage", "guarding", "parry", "dodging", "form"), &SkyFuryCore::resolve_hit);
	ClassDB::bind_method(D_METHOD("integrate_projectile", "position", "velocity", "delta", "gravity"), &SkyFuryCore::integrate_projectile);
	ClassDB::bind_method(D_METHOD("fracture_chunks", "center", "size", "count", "seed_value"), &SkyFuryCore::fracture_chunks);
	ClassDB::bind_method(D_METHOD("ai_steering", "position", "target", "style", "difficulty"), &SkyFuryCore::ai_steering);
	ClassDB::bind_method(D_METHOD("flight_step", "velocity", "input", "delta", "boost"), &SkyFuryCore::flight_step);
}

bool SkyFuryCore::segment_sphere_hit(const Vector3 &a, const Vector3 &b, const Vector3 &center, double radius) const {
	Vector3 ab = b - a;
	real_t denominator = ab.length_squared();
	if (denominator < 0.000001) {
		return a.distance_squared_to(center) <= radius * radius;
	}
	real_t t = std::clamp<real_t>((center - a).dot(ab) / denominator, real_t(0), real_t(1));
	return a.lerp(b, t).distance_squared_to(center) <= radius * radius;
}

Dictionary SkyFuryCore::resolve_hit(double damage, bool guarding, bool parry, bool dodging, int form) const {
	Dictionary result;
	result["damage"] = damage;
	result["stun"] = 0.18;
	result["ki_gain"] = damage * 0.22;
	result["counter"] = false;
	result["blocked"] = false;
	if (dodging) {
		result["damage"] = 0.0;
		result["stun"] = 0.0;
		result["counter"] = true;
	} else if (parry and guarding) {
		result["damage"] = damage * 0.08;
		result["stun"] = 0.65;
		result["counter"] = true;
		result["ki_gain"] = 28.0;
	} else if (guarding) {
		result["damage"] = damage * 0.22;
		result["stun"] = 0.08;
		result["blocked"] = true;
		result["ki_gain"] = 5.0;
	} else {
		result["damage"] = damage * (1.0 + form * 0.08);
	}
	return result;
}

Dictionary SkyFuryCore::integrate_projectile(const Vector3 &position, const Vector3 &velocity, double delta, double gravity) const {
	Vector3 next_velocity = velocity + Vector3(0, -1, 0) * gravity * delta;
	Vector3 next_position = position + next_velocity * delta;
	Dictionary result;
	result["position"] = next_position;
	result["velocity"] = next_velocity;
	result["ground"] = next_position.y <= -18.0;
	return result;
}

Array SkyFuryCore::fracture_chunks(const Vector3 &center, const Vector3 &size, int count, int seed_value) const {
	Array chunks;
	uint32_t state = static_cast<uint32_t>(seed_value) + 0x9e3779b9u;
	auto random = [&state]() -> double {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return static_cast<double>(state & 0x00ffffffu) / 16777215.0;
	};
	for (int i = 0; i < MAX(1, count); ++i) {
		Vector3 local(
				(random() - .5) * size.x * .84,
				(random() - .5) * size.y * .84,
				(random() - .5) * size.z * .84);
		Dictionary chunk;
		chunk["position"] = center + local;
		double chunk_size = (.18 + random() * .37) * std::min(std::min(size.x, size.y), size.z);
		chunk["size"] = Vector3(chunk_size, chunk_size, chunk_size);
		chunk["velocity"] = Vector3((random() - .5) * 14.0, 2.0 + random() * 8.0, (random() - .5) * 14.0);
		chunk["angular"] = Vector3((random() - .5) * 10.0, (random() - .5) * 10.0, (random() - .5) * 10.0);
		chunks.push_back(chunk);
	}
	return chunks;
}

Vector3 SkyFuryCore::ai_steering(const Vector3 &position, const Vector3 &target, int style, int difficulty) const {
	Vector3 direction = (target - position).normalized();
	Vector3 side = direction.cross(Vector3(0, 1, 0)).normalized();
	double aggression = .65 + difficulty * .12;
	double wave = std::sin((position.x + position.z) * .002);
	if (style == 1) {
		return (direction * aggression + side * wave * .55).normalized();
	}
	if (style == 2) {
		return direction * 1.15;
	}
	if (style == 3) {
		return (direction * (position.distance_to(target) < 5.0 ? .25 : .8) + side * .35).normalized();
	}
	if (style == 4) {
		return direction * (position.distance_to(target) < 12.0 ? .15 : 1.0);
	}
	if (style == 5) {
		return (direction + Vector3(0, .25, 0)).normalized();
	}
	return direction * aggression;
}

Vector3 SkyFuryCore::flight_step(const Vector3 &velocity, const Vector2 &input, double delta, bool boost) const {
	Vector3 next = velocity;
	real_t speed = boost ? 30.0 : 18.0;
	next.x = Math::move_toward(next.x, static_cast<real_t>(input.x * speed), static_cast<real_t>(delta * 38.0));
	next.z = Math::move_toward(next.z, static_cast<real_t>(input.y * speed), static_cast<real_t>(delta * 38.0));
	next.y = Math::move_toward(next.y, static_cast<real_t>(-input.y * 18.0 + 2.0), static_cast<real_t>(delta * 24.0));
	return next;
}

} // namespace godot
