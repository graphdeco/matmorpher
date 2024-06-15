#pragma once

#include "Rendering/Texture.hpp"
#include "Rendering/Program.hpp"
#include "Rendering/Mesh.hpp"
#include "Rendering/FBO.hpp"
#include "Utils/Common.hpp"

#include <memory>


/// Pencil texture, used for editing an interpolation map.
class Pencil {
public:
    /// Width/Height of the interpolation texture.
    Pencil(int width, int height);

    // Width of the interpilation texture
    GLsizei width() const { return width_; }
    /// Height of the interpolation texture
    GLsizei height() const { return height_; }
    /// Updates the interpolatin texture by increment the currently selected
    /// material the given mouse location.
    void update(float mouseX, float mouseY);
    /// The interpolation texture 
    Texture& texture() const;
    /// Sets a global interpolation value for all channels.
    void set_global_value(const std::vector<float>& vals);
    /// Returns the index of the currently selected material. 
    int selected_material() const { return material_index_; }
    /// Selects the material index to paint with.
    void select_material(int index);
    /// Radius of the pencil.
    float radius() const { return radius_; }
    /// Change the radius of the pencil
    void set_radius(float radius);
    /// Returns the current per-frame increment of the pencil. 
    float increment() const { return increment_; }
    /// Changes the per-frame increment value.
    void set_increment(float increment);
    /// Whether or not to wrap around the egdes of the texture (overflow).
    void set_wrap(bool wrap);

    static const float min_radius;
    static const float max_radius;
    static const float min_increment;
    static const float max_increment;

private:
    Program pencil_program_;
    GLsizei width_, height_;

    UPtr<FBO> front_buffer_;
    UPtr<FBO> back_buffer_;

    float radius_, increment_;
    int material_index_;

    /// Updates the current interpolation texture by drawing in it.
    void draw();
};