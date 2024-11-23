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

/// Represents a mesh, loaded in the GPU's memory
class Mesh {
public:
    Mesh();
    ~Mesh();
    void draw() const;

    /// Returns the model matrix associated to this mesh
    virtual glm::mat4 matrix() const;

private:
    GLuint VAO_, VBO_, EBO_;

protected:
    std::vector<Vertex> vertices_;
    std::vector<GLuint> indices_;

    /// Creates the vertices and index array of the mesh.
    void setup();
    /// Draws the mesh with the currently used pipeline.
    virtual void draw_elements() const;
};

/// Represents a mesh that supports tesselation during rendering.
class PatchedMesh : public Mesh {
public:
    PatchedMesh(int patch_size);

protected:
    int patch_size_;
    void draw_elements() const override;
};

/// 3-vertex triangle
class Triangle : public Mesh {
public:
    Triangle();
};

/// Plane mesh with a user-defined number of triangle subdivisions.
/// 0 subdivisions is a quad made of two triangles. The mesh
/// lays in the xy plane.
class Plane : public Mesh {
public:
    Plane(int subdivisions=0);

    /// a (preloaded) two triangle 1x1 plane in the xy plane.
    static Plane& quad();
};

/// Tesselated xy plane
class PatchedPlane : public PatchedMesh {
public:
    PatchedPlane(int subdivisions=0);
};

/// Tesselated sphere
class PatchedSphere : public PatchedMesh {
public:
    PatchedSphere(int sectors, int stacks, float radius);
};


/// Simple 1x1x1 cube
class Cube : public Mesh
{
public:
    Cube();

    static Cube& unit();
};