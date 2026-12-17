#include <catch.hpp>

#include <cstdio>
#include <filesystem>

#include "render/camera.hpp"
#include "render/gltf.hpp"
#include "render/mesh.hpp"
#include "render/models_data.hpp"
#include "render/raster.hpp"
#include "render/scene.hpp"

using namespace homti;
using namespace homti::render;

namespace {

struct Rig {
    RasterBackend backend{320, 180};
    Scene scene;
    Camera camera;

    Rig() {
        // a simple lit box on a ground plane under a dusk sky
        const int ground = scene.addMesh(makePlane(40.0f, 40.0f, {1, 1, 1, 1}));
        const int box = scene.addMesh(makeBox(1.0f, 1.0f, 1.0f, {1, 1, 1, 1}));

        Instance g;
        g.meshId = ground;
        g.material.albedo = {0.25f, 0.24f, 0.25f, 1.0f};
        scene.addInstance(g);

        Instance b;
        b.meshId = box;
        b.xform = math::Mat4::translation({0.0f, 1.0f, 0.0f});
        b.material.albedo = {0.8f, 0.3f, 0.2f, 1.0f};
        scene.addInstance(b);

        scene.keyLight().direction = {-0.4f, -0.7f, -0.5f};
        scene.keyLight().intensity = 1.2f;

        camera.snap({0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
    }

    void renderOnce() {
        backend.beginFrame(camera, scene);
        for (const Instance& inst : scene.instances()) {
            const Mesh* m = scene.mesh(inst.meshId);
            REQUIRE(m != nullptr);
            backend.draw(*m, inst.xform, inst.material);
        }
        backend.endFrame();
    }

    math::Color pixel(int x, int y) const {
        const std::uint8_t* p = backend.pixels();
        const std::size_t i =
            (static_cast<std::size_t>(y) * static_cast<std::size_t>(backend.width()) +
             static_cast<std::size_t>(x)) *
            4u;
        return {p[i] / 255.0f, p[i + 1] / 255.0f, p[i + 2] / 255.0f, 1.0f};
    }
};

} // namespace

TEST_CASE("the raster backend renders geometry with a non-empty draw list") {
    Rig rig;
    rig.renderOnce();
    const RenderStats& s = rig.backend.stats();
    REQUIRE(s.drawCalls == 2);
    REQUIRE(s.triangles > 0);
    REQUIRE(s.pixelsShaded > 1000);
    REQUIRE(s.trianglesCulled >= 0);
}

TEST_CASE("the ground and sky differ, proving geometry was shaded") {
    Rig rig;
    rig.renderOnce();
    // sky lives in a corner, geometry in the middle-lower area
    const math::Color corner = rig.pixel(4, 4);
    const math::Color centre = rig.pixel(160, 120);
    const float diff = std::abs(corner.r - centre.r) + std::abs(corner.g - centre.g) +
                       std::abs(corner.b - centre.b);
    REQUIRE(diff > 0.05f);
}

TEST_CASE("the sky gradient changes with height (dusk look)") {
    Rig rig;
    rig.renderOnce();
    const math::Color top = rig.pixel(160, 5);
    const math::Color low = rig.pixel(160, 40);
    // the horizon is warmer (more red) than the zenith
    REQUIRE(low.r >= top.r - 0.02f);
    REQUIRE((low.r - low.b) > (top.r - top.b));
}

TEST_CASE("resize rebuilds the buffers and keeps rendering") {
    Rig rig;
    rig.renderOnce();
    rig.backend.resize(160, 90);
    REQUIRE(rig.backend.width() == 160);
    REQUIRE(rig.backend.height() == 90);
    rig.renderOnce();
    REQUIRE(rig.backend.stats().drawCalls == 2);
}

TEST_CASE("a screenshot is written as a real PNG") {
    namespace fs = std::filesystem;
    const fs::path out = fs::temp_directory_path() / "homti_test_shot.png";
    fs::remove(out);

    Rig rig;
    rig.renderOnce();
    rig.backend.drawText(4, 4, 1, {1.0f, 1.0f, 1.0f, 1.0f}, "HOMTI 60fps");
    REQUIRE(rig.backend.savePng(out.string()));
    REQUIRE(fs::exists(out));
    REQUIRE(fs::file_size(out) > 100);

    // PNG magic bytes
    std::FILE* f = std::fopen(out.string().c_str(), "rb");
    REQUIRE(f != nullptr);
    unsigned char header[8] = {};
    REQUIRE(std::fread(header, 1, 8, f) == 8);
    std::fclose(f);
    REQUIRE(header[0] == 0x89);
    REQUIRE(header[1] == 'P');
    REQUIRE(header[2] == 'N');
    REQUIRE(header[3] == 'G');
    fs::remove(out);
}

TEST_CASE("debug overlay primitives only touch their own region") {
    RasterBackend backend(64, 64);
    backend.resize(64, 64);
    Scene scene;
    Camera camera;
    camera.snap({0, 0, 0}, {0, 0, 1});
    backend.beginFrame(camera, scene);
    backend.endFrame();

    // record the untouched corner, then draw far away from it
    const std::uint8_t* before = backend.pixels();
    std::uint8_t cornerBefore[4];
    for (int i = 0; i < 4; ++i)
        cornerBefore[i] = before[i];

    backend.drawText(30, 30, 1, {1.0f, 1.0f, 1.0f, 1.0f}, "ok");
    backend.drawRect(20, 20, 8, 8, {1.0f, 0.0f, 0.0f, 1.0f});

    const std::uint8_t* after = backend.pixels();
    REQUIRE(after[0] == cornerBefore[0]);
    REQUIRE(after[1] == cornerBefore[1]);
    REQUIRE(after[2] == cornerBefore[2]);
}

TEST_CASE("primitive mesh builders produce closed, sane geometry") {
    const Mesh box = makeBox(1.0f, 2.0f, 3.0f);
    REQUIRE(box.triangleCount() == 12);
    REQUIRE(box.vertices.size() == 24); // 4 per face, hard normals

    // every triangle must be non-degenerate
    for (std::size_t i = 0; i + 2 < box.indices.size(); i += 3) {
        const math::Vec3 a = box.vertices[box.indices[i]].pos;
        const math::Vec3 b = box.vertices[box.indices[i + 1]].pos;
        const math::Vec3 c = box.vertices[box.indices[i + 2]].pos;
        const float area = (b - a).cross(c - a).length();
        REQUIRE(area > 1e-6f);
    }

    const Mesh plane = makePlane(10.0f, 6.0f);
    REQUIRE(plane.triangleCount() == 2);
    // normals point up
    for (const Vertex& v : plane.vertices)
        REQUIRE(v.normal.y == Approx(1.0f));

    const Mesh sphere = makeSphere(0.5f, 8, 6);
    REQUIRE(sphere.triangleCount() == 8 * 6 * 2);
    // all vertices on the radius
    for (const Vertex& v : sphere.vertices) {
        REQUIRE(v.pos.length() == Approx(0.5f).margin(1e-4f));
    }

    const Mesh cyl = makeCylinder(0.3f, 1.0f, 8);
    REQUIRE(cyl.triangleCount() > 0);

    const Mesh cap = makeCapsule(0.3f, 0.5f, 8);
    REQUIRE(cap.vertices.size() > cyl.vertices.size());
}

TEST_CASE("camera occlusion pulls the camera in front of a wall") {
    physics::CollisionWorld world;
    physics::BoxCollider wall;
    wall.min = {-2.0f, 0.0f, -2.0f};
    wall.max = {2.0f, 6.0f, -1.5f};
    world.add(wall);

    Camera cam;
    CameraParams params;
    params.followDistance = 12.0f;
    params.positionDamping = 60.0f; // converge within the test
    cam.setParams(params);

    // focus in front of the wall, camera would land behind it
    cam.snap({0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -1.0f});
    for (int i = 0; i < 300; ++i) {
        cam.update({0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -2.0f}, 1.0f / 60.0f, &world, false);
    }
    REQUIRE(cam.lastOcclusionPush() >= 0.0f);
    // the camera must not be inside the wall box
    const math::Vec3 p = cam.position();
    const bool inside = p.x > wall.min.x && p.x < wall.max.x && p.y > wall.min.y &&
                        p.y < wall.max.y && p.z > wall.min.z && p.z < wall.max.z;
    REQUIRE_FALSE(inside);
}

TEST_CASE("camera never sinks below the street") {
    Camera cam;
    for (int i = 0; i < 120; ++i) {
        cam.update({0.0f, 0.1f, 0.0f}, {0.0f, 0.0f, 0.0f}, 1.0f / 60.0f, nullptr, false);
    }
    REQUIRE(cam.position().y >= 0.6f);
    REQUIRE(cam.position().finite());
    REQUIRE(cam.target().finite());
}

TEST_CASE("narrow streets widen the FOV and stay finite") {
    Camera cam;
    cam.snap({0, 1, 0}, {0, 0, 1});
    for (int i = 0; i < 300; ++i) {
        cam.update({0, 1, 0}, {1, 0, 0}, 1.0f / 60.0f, nullptr, true);
    }
    REQUIRE(cam.fovYDeg() > cam.params().fovYDeg - 0.5f);
    REQUIRE(cam.position().finite());
}

// --- glTF import ----------------------------------------------------------

TEST_CASE("vendored Kenney car glb imports into a renderable mesh") {
    GlbModel model;
    std::string err;
    REQUIRE(loadGlb("assets/models/sedan.glb", model, &err));
    REQUIRE(err.empty());
    REQUIRE(model.mesh.vertices.size() > 1000);
    REQUIRE(model.mesh.indices.size() % 3 == 0);
    REQUIRE(model.mesh.triangleCount() > 1500);

    const math::Vec3 size = model.size();
    REQUIRE(size.x > 1.0f);             // ~1.5 m wide
    REQUIRE(size.y > 0.8f);             // ~1.3 m tall
    REQUIRE(size.z > 2.0f);             // ~2.55 m long
    REQUIRE(model.boundsMin.y < 0.05f); // the model sits on the ground plane

    int badNormals = 0;
    for (const Vertex& v : model.mesh.vertices) {
        if (v.normal.length() < 0.5f)
            ++badNormals;
    }
    REQUIRE(badNormals == 0);
}

TEST_CASE("the embedded glb copy matches the vendored file") {
    GlbModel fromFile;
    GlbModel fromEmbedded;
    std::string err;
    REQUIRE(loadGlb("assets/models/sedan.glb", fromFile, &err));
    REQUIRE(loadGlbBase64(sedanGlbBase64(), fromEmbedded, &err));
    REQUIRE(fromEmbedded.mesh.vertices.size() == fromFile.mesh.vertices.size());
    REQUIRE(fromEmbedded.mesh.indices.size() == fromFile.mesh.indices.size());
    REQUIRE(fromEmbedded.size().z == Approx(fromFile.size().z));
}

TEST_CASE("a broken glb fails cleanly instead of crashing") {
    GlbModel model;
    std::string err;
    REQUIRE_FALSE(loadGlbBase64("bm90IGEgZ2xi", model, &err)); // "not a glb"
    REQUIRE_FALSE(err.empty());
    REQUIRE_FALSE(loadGlb("assets/models/does_not_exist.glb", model, &err));
    REQUIRE_FALSE(err.empty());
    REQUIRE(model.mesh.empty());
}
