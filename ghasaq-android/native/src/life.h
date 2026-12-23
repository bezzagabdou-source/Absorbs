#pragma once
#include "city.h"
#include <godot_cpp/classes/multi_mesh.hpp>
namespace ghasaq {
struct Seg { const Line *pts; float len; int lane; float turn; };
struct Agent { int type; float hx, hz, h; bool bus, tall; std::vector<Seg> segs; float s = 0, v = 0, t = 0, x = 0, z = 0, yaw = 0, brake = 0, block = 0, honk = 0, bias = 1; int ind = 0; int state = 0; Vector2 last; RID body, shape; Node3D *view = nullptr; };
/** Vehicles follow real lanes, queue behind each other, obey signals and become free rigid bodies when hit. */
class Traffic : public Node3D {
	GDCLASS(Traffic, Node3D)
	enum { OFF, DRIVE, WRECK }; City *city = nullptr; std::vector<Agent> cars; Dice r = Dice(5, 16807); float clock = 0;
	OnLine at(const Agent &c, float s) const; void extend(Agent &c); void spawn(Agent &c, const Vector2 &p, const Vector2 &f, bool first); void think(Agent &c, float dt, const Vector2 &p, const Vector2 &f, float v); void off(Agent &c); void place(Agent &c); void layer(Agent &c, bool wreck); Seg seg(int lane) { const Lane &l = city->lanes[lane]; return { &l.pts, l.len, lane, -1 }; }
protected:
	static void _bind_methods();
public:
	~Traffic();
	void setup(Object *p_city) { city = Object::cast_to<City>(p_city); }
	void add_car(Node3D *view, const Vector3 &half, bool bus, bool tall);
	void update(float dt, const Vector2 &p, const Vector2 &f, float v, float density, bool first);
	void step(float dt); void clear(float x, float z, float radius); void sync();
	PackedFloat32Array lights(const Vector3 &cam, float night); // halos: x y z size r g b core
	PackedFloat32Array pools(const Vector3 &cam, float night); PackedFloat32Array shadows(const Vector3 &cam); PackedVector2Array spots() const; int count() const { return int(cars.size()); } int active() const { int n = 0; for (auto &c : cars) n += c.state != OFF; return n; }
};
struct Walker { int clip = 0; const Line *walk = nullptr; float len = 0, s = 0, sp = 1.2f, ph = 0, x = 0, z = 0, yaw = 0, scale = 1, tint = 0, k = 0; int dir = 1; bool idle = false, on = false, offv = false, moving_from = false; Vector2 from; };
/** Scanned pedestrians: they walk the pavements, wait at stops and jump clear of the car. */
class Crowd : public Node3D {
	GDCLASS(Crowd, Node3D)
	City *city = nullptr; std::vector<Walker> list; std::vector<float> lens; Dice r = Dice(11, 48271); float dur[4] = { 2.2f, 2.2f, 2.2f, 5 }; Ref<MultiMesh> mm[8]; PackedFloat32Array buf[8], blobs; int scared = 0;
	void place(Walker &p, const Vector2 &c, bool first); float project(const Walker &p, const Vector2 &q) const;
protected:
	static void _bind_methods();
public:
	void setup(Object *p_city, int n, const PackedFloat32Array &durations, const Array &meshes);
	void update(float dt, const Vector2 &p, const Vector2 &f, float v, const Vector2 &half, float density, bool first); PackedFloat32Array shadows() const { return blobs; } int get_scared() const { return scared; }
};
/** Every copy of every model in the city. Each frame it picks what the camera can really see (inside the picture, not hidden behind a building),
 *  what can throw a shadow into the picture and what the wet street mirrors, and hands the graphics chip three short lists per model. */
class Scatter : public Node3D {
	GDCLASS(Scatter, Node3D)
	struct Box { float x, z, ry, x0, z0, x1, z1, h; };
	struct Item { float m[16]; float x, y, z, r, top, hr; bool hidden = false; };
	struct List { Ref<MultiMesh> mm; std::vector<int> last; int n = -1; };
	struct Cell { float x0, z0, x1, z1; std::vector<int> ids; };
	struct Kind { std::vector<Item> items; std::vector<Cell> cells; List view[2], cast[2], refl; int stride = 12, cap = 0; float near = 20, far = 100, keep = 0; bool two = false, landmark = false, dirty = true, wild = false; Vector3 c; float rad = 1, top = 1, reach = 1; };
	std::vector<Box> boxes; std::vector<Kind> kinds; std::vector<float> sky[8]; int hidden = 0, drawn = 0; std::vector<int> ids, pick[5];
	bool covered(const Item &it, float dx, float dz, float d, float cy) const; void skyline(const Vector3 &cam); void fill(Kind &k, List &l, const std::vector<int> &o, bool bounds); void pose(Kind &k, Item &it);
protected:
	static void _bind_methods();
public:
	float shadow_far = 95, lod_scale = 1, far_scale = 1; bool reflect = true;
	void add_box(const PackedFloat32Array &b);
	int add_kind(const Dictionary &o, const PackedFloat32Array &items);
	int capacity(int kind) const { return kinds[kind].cap; }
	void connect_lists(int kind, const Array &view, const Array &cast, const Ref<MultiMesh> &refl);
	void set_color(int kind, int i, const Color &c); void set_pose(int kind, int i, const Transform3D &t);
	void set_limits(float p_shadow, float p_lod, float p_far, bool p_reflect) { shadow_far = p_shadow; lod_scale = p_lod; far_scale = p_far; reflect = p_reflect; for (Kind &k : kinds) k.dirty = true; }
	void update(const Vector3 &cam, const Array &frustum, const Vector3 &sun); int get_hidden() const { return hidden; } int get_drawn() const { return drawn; }
};
} // namespace ghasaq
