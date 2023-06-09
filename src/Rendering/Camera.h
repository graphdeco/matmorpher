#pragma once

#include <glm/glm.hpp>

class Camera {
private:
    glm::vec3 position_;

    float angleX_;
    float angleY_;
    float distance_;

    float minDist_;
    float sensitivity_;
    float zoomSpeed_;

    bool ignoreDelta_;

    float prevMouseX_;
    float prevMouseY_;

    void updatePosition();

public:
    Camera() = default;
    Camera(float distance, float minDist, float sensitivity, float zoomSpeed);

    void newDrag() { ignoreDelta_ = true; }
    void update(float mouseX, float mouseY);
    void zoom(float scrollDelta);
    glm::mat4 viewMatrix() const;
    glm::vec3 position() const { return position_; }
};