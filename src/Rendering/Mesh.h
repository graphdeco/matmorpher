#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <memory>
#include <utility>
#include <string>

#include "Texture.h"
#include "Program.h"

struct Vertex {
    glm::vec3 position;
    glm::vec2 texCoords;
    glm::vec3 normal;
    glm::vec3 tangent;
    glm::vec3 bitangent;
};

class Mesh {
private:
    GLuint VAO, VBO, EBO;
    bool loaded_ = false;

protected:
    std::vector<Vertex> vertices_;
    std::vector<GLuint> indices_;

    virtual void drawElements() const;

public:
    
    Mesh() = default;
    ~Mesh();

    void setup();
    void draw() const;
    bool loaded() const {
        return loaded_;
    };

    virtual glm::mat4 modelMatrix() const {
        return glm::mat4(1.f);
    }
};

class Triangle : public Mesh {
public:
    Triangle();
};

class Plane : public Mesh {
public:
    Plane(int subdivisions=0);
};

class PatchedPlane : public Mesh {
protected:
    void drawElements() const override;
public:
    PatchedPlane(int subdivisions=0);
};