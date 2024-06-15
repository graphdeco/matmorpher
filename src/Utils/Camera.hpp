#pragma once

#include <glm/glm.hpp>

/// Mouse-drag controlled camera.
class Camera {
public:
    enum class Mode { kRotateAround, kDragCenter };

    Camera() = default;
    Camera(float distance, float min_dist, float sensitivity, float zoom_speed);
    
    /// Called when a new continous drag begins.
    void new_drag() { ignore_delta_ = true; }
    /// Updates the position of the camera based on the new mouse
    /// position and motion mode.
    void update(float mouseX, float mouseY, Mode mode);
    /// Moves the camera away or towards its center of view.
    void zoom(float scroll_delta);
    /// Resets the center of the (target point) of the camera.
    void reset_center() { center_ = glm::vec3(0.f); }
    /// Returns the view matrix based on the camera's position
    /// and center of view.
    glm::mat4 view_matrix() const;
    /// Returns the current position of the camera (in world space). 
    glm::vec3 position() const { return position_; }

private:
    glm::vec3 position_;
    glm::vec2 prev_mouse_pos_;
    glm::vec2 angle_;
    glm::vec3 center_;
    float distance_;

    bool ignore_delta_;
    float min_dist_;
    float sensitivity_;
    float zoom_speed_;

    /// Computes and update the camera's position.
    void update_position();
};