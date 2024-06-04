#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <utility>
#include <string>

#include "Texture.hpp"
#include "Program.hpp"

struct Vertex {
    glm::vec3 position;
    glm::vec2 texCoords;
    glm::vec3 normal;
    glm::vec3 tangent;
    glm::vec3 bitangent;
};

class Mesh {
public:
    Mesh();
    ~Mesh();
    void draw() const;

    virtual glm::mat4 matrix() const;

private:
    GLuint VAO_, VBO_, EBO_;

protected:
    std::vector<Vertex> vertices_;
    std::vector<GLuint> indices_;

    void setup();
    virtual void draw_elements() const;
};

class PatchedMesh : public Mesh {
public:
    PatchedMesh(int patch_size);

protected:
    int patch_size_;
    void draw_elements() const override;
};

class Triangle : public Mesh {
public:
    Triangle();
};

class Plane : public Mesh {
public:
    Plane(int subdivisions=0);

    static Plane& quad();
};

class PatchedPlane : public PatchedMesh {
public:
    PatchedPlane(int subdivisions=0);
};

class PatchedSphere : public PatchedMesh {
public:
    PatchedSphere(int sectors, int stacks, float radius);
};