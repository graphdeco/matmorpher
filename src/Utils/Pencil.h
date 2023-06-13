#pragma once

#include "Rendering/Texture.h"
#include "Rendering/Program.h"
#include "Rendering/Mesh.h"
#include "Rendering/FBO.h"
#include <memory>
#include <optional>
#include <functional>


class Pencil {
private:
    template<typename T>
    using SPtr = std::shared_ptr<T>;
    template<typename T>
    using UPtr = std::shared_ptr<T>;

    UPtr<FBO> frontBuffer_;
    UPtr<FBO> backBuffer_;

    Program program_;
    Plane plane_;

    float radius_ = 0.1f;

    void draw();

public:
    std::optional<std::function<void()>> onUpdate = std::nullopt;

    Pencil(int width, int height);

    void update(float mouseX, float mouseY);
    SPtr<Texture> texture() const { return frontBuffer_->texture(); }
    void reloadShaders();
    void setGlobalValue(float val);
    void setCurrentMaterial(int id);
    void setRadius(float r);
    float radius() const { return radius_; }
};