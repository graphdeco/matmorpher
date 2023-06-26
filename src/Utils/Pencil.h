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
    std::unique_ptr<FBO> frontBuffer_;
    std::unique_ptr<FBO> backBuffer_;

    Program program_;
    Plane plane_;

    float radius_ = 0.1f;
    float increment_ = 0.1f;
    int currMaterial_ = 0;

    void draw();

public:
    std::optional<std::function<void()>> onUpdate = std::nullopt;

    Pencil(int width, int height);

    void update(float mouseX, float mouseY);
    std::shared_ptr<Texture> texture() const { return frontBuffer_->texture(); }
    void reloadShaders();
    void setGlobalValue(float v1 = 1.f, float v2 = 0.f, float v3 = 0.f, float v4 = 0.f);
    void setCurrentMaterial(int id);
    int currentMaterial() const { return currMaterial_; }
    void setRadius(float r);
    float radius() const { return radius_; }
    void setIncrement(float i);
    float increment() const { return increment_; }
    void setWrap(bool wrap);

    float minRadius() const { return 0.01f; }
    float maxRadius() const { return 0.5f; }
    float minIncrement() const { return 0.01f; }
    float maxIncrement() const { return 0.2f; }
};