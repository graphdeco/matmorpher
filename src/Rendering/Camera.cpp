#include <glad/glad.h>

#include <glm/glm.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale
#include <glm/ext/matrix_clip_space.hpp> // glm::perspective
#include <glm/ext/scalar_constants.hpp> // glm::pi
#include <glm/gtc/type_ptr.hpp>

#include "Camera.h"
#include "Utils/MathUtils.h"


Camera::Camera(float distance, float minDist, float sensitivity, float zoomSpeed) :
center_(0.f), angleX_(0.f), angleY_(0.f), distance_(distance), minDist_(minDist),
sensitivity_(sensitivity), zoomSpeed_(zoomSpeed), ignoreDelta_(true)
{
    updatePosition();
}

void Camera::updatePosition() {
    // Compute the new position
    float theta = glm::pi<float>() / 2.f - angleX_;
    float phi = angleY_;
    position_.x = distance_ * std::sin(theta) * std::sin(phi);
    position_.y = distance_ * std::cos(theta);
    position_.z = distance_ * std::sin(theta) * std::cos(phi);
    position_ += center_;
}

void Camera::update(float mouseX, float mouseY, MoveMode mode) {
    if(ignoreDelta_) {
        prevMouseX_ = mouseX;
        prevMouseY_ = mouseY;
        ignoreDelta_ = false;
        return;
    }

    float dx = mouseX - prevMouseX_;
    float dy = mouseY - prevMouseY_;

    if(mode == RotateAround) {
        angleY_ -= dx * sensitivity_;
        angleX_ += dy * sensitivity_;

        float hpi = glm::pi<float>() * 0.5f;
        angleX_ = clamp(angleX_, -hpi*0.9999f, hpi*0.9999f);

    } else {
        // Retrieve local-to-world transformation
        glm::mat3 orient = glm::mat3(glm::inverse(viewMatrix()));
        glm::vec3 offset = orient * glm::vec3(-dx, 0.f, 0.f);
        offset.y += dy;
        offset *= sensitivity_;
        center_ += offset;
    }
    
    prevMouseX_ = mouseX;
    prevMouseY_ = mouseY;

    updatePosition();
}

void Camera::zoom(float scrollDelta) {
    distance_ -= scrollDelta * zoomSpeed_;
    if(distance_ < minDist_) {
        distance_ = minDist_;
    }
    updatePosition();
}

glm::mat4 Camera::viewMatrix() const {
    return glm::lookAt(position_, center_, glm::vec3(0.f, 1.f, 0.f));
}