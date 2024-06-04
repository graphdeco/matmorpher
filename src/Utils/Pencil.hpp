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

    GLsizei width() const { return width_; }
    GLsizei height() const { return height_; }
    void update(float mouseX, float mouseY);
    Texture2D& texture() const;
    void set_global_value(const std::vector<float>& vals);
    int selected_material() const { return material_index_; }
    void select_material(int index);
    float radius() const { return radius_; }
    void set_radius(float radius);
    float increment() const { return increment_; }
    void set_increment(float increment);
    void set_wrap(bool wrap);

    static const float min_radius;
    static const float max_radius;
    static const float min_increment;
    static const float max_increment;

    void reload_shaders();

private:
    Program pencil_program_;
    GLsizei width_, height_;

    std::unique_ptr<FBO> front_buffer_;
    std::unique_ptr<FBO> back_buffer_;

    float radius_;
    float increment_;
    int material_index_;

    void draw();
};