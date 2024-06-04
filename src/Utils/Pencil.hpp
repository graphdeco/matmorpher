#pragma once

#include "Rendering/Texture.hpp"
#include "Rendering/Program.hpp"
#include "Rendering/Mesh.hpp"
#include "Rendering/FBO.hpp"
#include <memory>
#include <optional>
#include <functional>


class Pencil {
public:
    Pencil(int width, int height);

    void update(float mouseX, float mouseY);
    Texture2D& texture() const { return dynamic_cast<Texture2D&>(front_buffer_->color(0)); }
    void set_global_value(const std::vector<float>& vals);
    int selected_material() const { return material_index_; }
    void select_material(int index);
    float radius() const { return radius_; }
    void set_radius(float radius);
    float increment() const { return increment_; }
    void set_increment(float increment);
    void set_wrap(bool wrap);

    float min_radius() const { return 0.01f; }
    float max_radius() const { return 0.5f; }
    float min_increment() const { return 0.01f; }
    float max_increment() const { return 0.2f; }

    void reload_shaders();

private:
    Program pencil_program_;

    std::unique_ptr<FBO> front_buffer_;
    std::unique_ptr<FBO> back_buffer_;
    Plane drawing_plane_;

    float radius_;
    float increment_;
    int material_index_;

    void draw();
};