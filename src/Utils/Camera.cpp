#include <glad/glad.h>

#include <glm/glm.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale
#include <glm/ext/matrix_clip_space.hpp> // glm::perspective
#include <glm/ext/scalar_constants.hpp> // glm::pi
#include <glm/gtc/type_ptr.hpp>

#include "Camera.hpp"
#include "Maths/Utils.hpp"


Camera::Camera(float distance, float min_dist, float sensitivity, float zoom_speed)
: center_(0.f),
    angle_(0.f),
    distance_(distance),
    min_dist_(min_dist),
    sensitivity_(sensitivity),
    zoom_speed_(zoom_speed),
    ignore_delta_(true)
{
    update_position();
}

void Camera::update_position() {
    // Compute the new position
    float theta = glm::pi<float>() / 2.f - angle_.x;
    float phi = angle_.y;
    position_.x = distance_ * std::sin(theta) * std::sin(phi);
    position_.y = distance_ * std::cos(theta);
    position_.z = distance_ * std::sin(theta) * std::cos(phi);
    position_ += center_;
}

void Camera::update(float mouseX, float mouseY, Mode mode) {
    glm::vec2 mouse_pos(mouseX, mouseY);
    if(ignore_delta_) {
        prev_mouse_pos_ = mouse_pos;
        ignore_delta_ = false;
        return;
    }

    glm::vec2 delta = mouse_pos - prev_mouse_pos_;

    switch(mode){
    case Mode::kRotateAround:
    {
        angle_.y -= delta.x * sensitivity_;
        angle_.x += delta.y * sensitivity_;
        float hpi = glm::pi<float>() * 0.5f;
        angle_.x = clamp(angle_.x, -hpi*0.9999f, hpi*0.9999f);
        break;
    }
    case Mode::kDragCenter:
    {
        // Retrieve local-to-world transformation
        glm::mat3 orient = glm::mat3(glm::inverse(view_matrix()));
        glm::vec3 offset = orient * glm::vec3(-delta.x, 0.f, 0.f);
        offset.y += delta.y;
        offset *= sensitivity_;
        center_ += offset;
        break;
    }
    }

    prev_mouse_pos_ = mouse_pos;

    update_position();
}

void Camera::zoom(float scroll_delta) {
    distance_ -= scroll_delta * zoom_speed_;
    if(distance_ < min_dist_) {
        distance_ = min_dist_;
    }
    update_position();
}

glm::mat4 Camera::view_matrix() const {
    return glm::lookAt(position_, center_, glm::vec3(0.f, 1.f, 0.f));
}