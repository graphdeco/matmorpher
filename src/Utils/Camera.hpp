#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    enum class Mode { kRotateAround, kDragCenter };

    Camera() = default;
    Camera(float distance, float min_dist, float sensitivity, float zoom_speed);

    void new_drag() { ignore_delta_ = true; }
    void update(float mouseX, float mouseY, Mode mode);
    void zoom(float scroll_delta);
    void reset_center() { center_ = glm::vec3(0.f); }
    glm::mat4 view_matrix() const;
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

    void update_position();
};