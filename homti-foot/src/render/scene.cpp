#include "render/scene.hpp"

namespace homti::render {

int Scene::addMesh(Mesh mesh) {
    meshes_.push_back(std::move(mesh));
    return static_cast<int>(meshes_.size()) - 1;
}

const Mesh* Scene::mesh(int id) const {
    if (id < 0 || id >= static_cast<int>(meshes_.size()))
        return nullptr;
    return &meshes_[static_cast<std::size_t>(id)];
}

int Scene::addTexture(Texture tex) {
    textures_.push_back(std::move(tex));
    return static_cast<int>(textures_.size()) - 1;
}

const Texture* Scene::texture(int id) const {
    if (id < 0 || id >= static_cast<int>(textures_.size()))
        return nullptr;
    return &textures_[static_cast<std::size_t>(id)];
}

Instance& Scene::addInstance(const Instance& inst) {
    instances_.push_back(inst);
    return instances_.back();
}

void Scene::clear() {
    meshes_.clear();
    textures_.clear();
    instances_.clear();
    for (PointLight& p : points_)
        p = PointLight{};
    key_ = DirectionalLight{};
    sky_ = SkyParams{};
}

} // namespace homti::render
