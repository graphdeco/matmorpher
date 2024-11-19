#include <glad/glad.h>

#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Mesh.hpp"
#include "Maths/Utils.hpp"

#define DEBUG

Mesh::~Mesh() {
    glDeleteVertexArrays(1, &VAO_);
    glDeleteBuffers(1, &VBO_);
    glDeleteBuffers(1, &EBO_);

    #ifdef DEBUG
    std::cout << "Deleted VAO " << VAO_
              << ", VBO " << VBO_
              << ", EBO " << EBO_ << std::endl;
    #endif
}

Mesh::Mesh() {
    glCreateVertexArrays(1, &VAO_);
    glCreateBuffers(1, &VBO_);
    glCreateBuffers(1, &EBO_);

    #ifdef DEBUG
    std::cout << "Created VAO " << VAO_
              << ", VBO " << VBO_
              << ", EBO " << EBO_ << std::endl;
    #endif
}

void Mesh::setup() {
    glBindVertexArray(VAO_);
    
    glBindBuffer(GL_ARRAY_BUFFER, VBO_);
    glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(Vertex),
                &vertices_[0], GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(GLuint), 
                &indices_[0], GL_STATIC_DRAW);

    // vertex positions
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                (void*)0);
    // vertex texture coords
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                (void*)offsetof(Vertex, texCoords));
    // vertex normals
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                (void*)offsetof(Vertex, normal));
    // vertex tangent
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                (void*)offsetof(Vertex, tangent));
    // vertex bitangent
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                (void*)offsetof(Vertex, bitangent));

    glBindVertexArray(0);
}

void Mesh::draw() const {
    glBindVertexArray(VAO_);
    draw_elements();
    glBindVertexArray(0);
}

void Mesh::draw_elements() const {
    glDrawElements(GL_TRIANGLES, indices_.size(), GL_UNSIGNED_INT, 0);
}

glm::mat4 Mesh::matrix() const {
    return glm::mat4(1.f);
}

PatchedMesh::PatchedMesh(int patch_size) : Mesh(), patch_size_(patch_size) {

}

void PatchedMesh::draw_elements() const {
    glPatchParameteri(GL_PATCH_VERTICES, patch_size_);
    glDrawElements(GL_PATCHES, indices_.size(), GL_UNSIGNED_INT, 0);
}


Triangle::Triangle() : Mesh() {
    glm::vec3 T(1.f, 0.f, 0.f);
    glm::vec3 B(0.f, 1.f, 0.f);
    glm::vec3 N(0.f, 0.f, 1.f);
    vertices_.push_back({
        glm::vec3(-0.5f, -0.5f, 0.f),
        glm::vec2(0.f, 0.f),
        N, T, B});
    vertices_.push_back({
        glm::vec3(0.5f, -0.5f, 0.f),
        glm::vec2(0.5f, 0.5f),
        N, T, B});
    vertices_.push_back({
        glm::vec3(0.0f,  0.5f, 0.f),
        glm::vec2(1.f, 0.f),
        N, T, B});

    indices_.push_back(0);
    indices_.push_back(1);
    indices_.push_back(2);

    setup();
}

Plane::Plane(int subdivisions) : Mesh() {
    const auto& vert = [&](float x, float y, float z) {
        vertices_.push_back({
            glm::vec3(x, y, z),
            glm::vec2(x+1.f, y+1.f)/2.f,
            glm::vec3(0.f, 0.f, 1.f),
            glm::vec3(1.f, 0.f, 0.f),
            glm::vec3(0.f, 1.f, 0.f)
        });
    };

    const auto& tri = [&](int a, int b, int c) {
        indices_.push_back(a);
        indices_.push_back(b);
        indices_.push_back(c);
    };

    float x = -1.f;
    float y = -1.f;
    float s = 2.f / static_cast<float>(subdivisions+1);
    int n = subdivisions+2;
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            vert(x, y, 0.f);
            x += s;
        }
        x = -1.f;
        y += s;
    }

    for(int i = 0; i < n-1; i++){
        for(int j = 0; j < n-1; j++){
            tri(i*n+j, i*n+j+1, (i+1)*n+j);
            tri(i*n+j+1, (i+1)*n+j+1, (i+1)*n+j);
        }
    }

    setup();
}

Plane& Plane::quad() {
    static Plane plane(0);
    return plane;
}

PatchedPlane::PatchedPlane(int subdivisions) : PatchedMesh(4) {
    const auto& vert = [&](float x, float y, float z) {
        float u = clamp((x+1.f)/2.f, 0.f, 1.f);
        float v = clamp((y+1.f)/2.f, 0.f, 1.f);
        vertices_.push_back({
            glm::vec3(x, y, z),
            glm::vec2(u, v),
            glm::vec3(0.f, 0.f, 1.f),
            glm::vec3(1.f, 0.f, 0.f),
            glm::vec3(0.f, 1.f, 0.f)
        });
    };

    float x = -1.f;
    float y = -1.f;
    float s = 2.f / static_cast<float>(subdivisions+1);
    int n = subdivisions+2;
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            vert(x, y, 0.f);
            x += s;
        }
        x = -1.f;
        y += s;
    }

    for(int i = 0; i < n-1; i++){
        for(int j = 0; j < n-1; j++){
            int index = j + i*n;

            indices_.push_back(index);
            indices_.push_back(index + 1);
            indices_.push_back(index + n);
            indices_.push_back(index + n + 1);
        }
    }

    setup();
}


PatchedSphere::PatchedSphere(int sectors, int stacks, float radius) : PatchedMesh(4) {
    const float pi = glm::pi<float>();
    
    const auto& vert = [&](float theta, float phi) {
        // y+ is up
        float x = radius * std::sin(theta) * std::cos(phi);
        float y = radius * std::cos(theta);
        float z = radius * std::sin(theta) * std::sin(phi);

        glm::vec3 P(x, y, z);
        glm::vec3 N = P/radius;
        glm::vec3 T = glm::mat3(glm::rotate(glm::mat4(1.f), theta, glm::vec3(0.f,1.f,0.f))) * glm::vec3(1.f,0.f,0.f);
        glm::vec3 B = glm::cross(N, T);
        
        float u = 2.f*phi/(2.f*pi);
        float v = 1.f - theta/pi;
        glm::vec2 UV(2.f*u, 2.f*v + 0.5);

        vertices_.push_back({P, UV, N, T, B});
    };

    for(int i = 0; i <= stacks; i++){
        for(int j = 0; j <= sectors; j++){
            float fi = static_cast<float>(i)/static_cast<float>(stacks);
            float fj = static_cast<float>(j)/static_cast<float>(sectors);
            float theta = pi*fi;
            float phi = 2.f*pi*fj;
            vert(theta, phi);
        }
    }

    int n = sectors+1;
    for(int i = 0; i < stacks; i++){
        for(int j = 0; j < sectors; j++){
            int k1 = j + i*n;
            int k2 = (j+1) + i*n;
            int k3 = j + (i+1)*n;
            int k4 = (j+1) + (i+1)*n;

            indices_.push_back(k1);
            indices_.push_back(k2);
            indices_.push_back(k3);
            indices_.push_back(k4);
        }
    }

    setup();
}


Cube::Cube() : Mesh() {
    // bottom face
    vertices_.push_back({ // 0
        glm::vec3(-1.f, -1.f, -1.f),
        glm::vec2(0.f, 0.f),
        glm::vec3(0.f, -1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });
    vertices_.push_back({ // 1
        glm::vec3(1.f, -1.f, -1.f),
        glm::vec2(1.f, 0.f),
        glm::vec3(0.f, -1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });
    vertices_.push_back({ // 2
        glm::vec3(1.f, -1.f, 1.f),
        glm::vec2(1.f, 1.f),
        glm::vec3(0.f, -1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });
    vertices_.push_back({ // 3
        glm::vec3(-1.f, -1.f, 1.f),
        glm::vec2(0.f, 1.f),
        glm::vec3(0.f, -1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });

    // top face
    vertices_.push_back({ // 4
        glm::vec3(-1.f, 1.f, -1.f),
        glm::vec2(0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });
    vertices_.push_back({ // 5
        glm::vec3(1.f, 1.f, -1.f),
        glm::vec2(1.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });
    vertices_.push_back({ // 6
        glm::vec3(1.f, 1.f, 1.f),
        glm::vec2(1.f, 1.f),
        glm::vec3(0.f, 1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });
    vertices_.push_back({ // 7
        glm::vec3(-1.f, 1.f, 1.f),
        glm::vec2(0.f, 1.f),
        glm::vec3(0.f, 1.f, 0.f),
        glm::vec3(1.f, 0.f, 0.f),
        glm::vec3(0.f, 1.f, 0.f)
    });

    auto tri = [this](int i, int j, int k) {
        indices_.push_back(i);
        indices_.push_back(j);
        indices_.push_back(k);
    };

    tri(2, 1, 0);
    tri(3, 2, 0);
    tri(1, 2, 5);
    tri(2, 6, 5);
    tri(0, 1, 5);
    tri(0, 5, 4);
    tri(3, 0, 4);
    tri(3, 4, 7);
    tri(7, 6, 3);
    tri(6, 2, 3);
    tri(4, 5, 6);
    tri(6, 7, 4);

    setup();
}

Cube& Cube::unit() {
    static Cube cube;
    return cube;
}