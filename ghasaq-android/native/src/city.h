// The city as the simulation sees it: roads, lanes, crossings, walls. Baked once by ghasaq/scripts/bake-native.mjs.
#pragma once
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <vector>
#include <array>

namespace ghasaq {
using namespace godot;

typedef std::vector<Vector2> Line; // x = east, y = south
struct OnLine { Vector2 p, t; };
OnLine point_at(const Line &l, float d);
float length_of(const Line &l);
bool inside(const Line &l, float x, float z);
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float wrap(float a) { return Math::atan2(Math::sin(a), Math::cos(a)); }

/** the small generator of the web game, so both versions deal the same cards */
struct Dice { int64_t s, k; Dice(int64_t seed, int64_t mul) : s(seed), k(mul) {} float operator()() { s = (s * k) % 2147483647LL; return float(double(s) / 2147483647.0); } };

struct Way { int lane; float turn, len; Line path; };
struct Lane { int edge, to; float len; Line pts; std::vector<Way> next; };
struct Edge { int a, b, axis, kind; float hw, len; Line line; };
struct Node_ { Vector2 p; bool signal; int roads; };
struct Phase { int g = 0; bool y = false, red = false; };
struct Lawn { Line loop; Rect2 box; };

/** Holds the road network and the solid world. Everything that drives or walks asks this node. */
class City : public Node3D {
	GDCLASS(City, Node3D)
protected:
	static void _bind_methods();
public:
	std::vector<Node_> nodes; std::vector<Edge> edges; std::vector<Lane> lanes; std::vector<Line> walks; std::vector<Vector2> stops; std::vector<Lawn> lawns; std::vector<Phase> phase;
	std::vector<RID> bodies, shapes; float clock = 0;
	~City();
	void setup(const Dictionary &d);
	void build_walls(const PackedFloat32Array &solids, const PackedByteArray &kerbs, const PackedFloat32Array &wall);
	bool is_grass(float x, float z) const;
	Dictionary nearest_road(float x, float z) const;
	void tick_signals(float dt);
	int signal_state(int node, int axis) const; // 0 red, 1 amber, 2 green
};

/** turns the baked vertex blocks into meshes */
class MeshBin : public Object {
	GDCLASS(MeshBin, Object)
protected:
	static void _bind_methods();
public:
	static Ref<ArrayMesh> build(const PackedByteArray &data, const Array &surfaces);
	/** a scanned person: first pose as a mesh (near and far), every pose as two pictures for the shader */
	static Dictionary person(const PackedByteArray &data, const PackedByteArray &lod, int v, int i, int f, float ext, int wide);
	/** writes a list of soft sprites (x y z size, r g b w) into a batch */
	static void sprites(const Ref<MultiMesh> &mm, const PackedFloat32Array &list);
};
/** soft particles: 0 water spray, 1 tyre smoke, 2 sparks */
class Motes : public Node3D {
	GDCLASS(Motes, Node3D)
	struct P { Vector3 p, v; float life = 0, max = 1; int kind = 0; }; std::vector<P> list; size_t at = 0; Ref<MultiMesh> mm; PackedFloat32Array buf; bool was = false;
protected:
	static void _bind_methods();
public:
	void setup(const Ref<MultiMesh> &m, int n); void emit_one(int kind, const Vector3 &p, const Vector3 &v, float life); int update(float dt);
};
} // namespace ghasaq
