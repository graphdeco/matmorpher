#pragma once

#include "Shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <string>
#include <optional>
#include <functional>

class Program {
private:
    GLuint id_;

    struct ShaderInfo {
        std::string path;
        GLuint type;
    };
    std::vector<ShaderInfo> shaderInfos_;

    GLuint location(const std::string& name) const {
        return glGetUniformLocation(id_, name.c_str());
    }

public:
    std::optional<std::function<void()>> onReload;

    Program();
    ~Program();
    
    void addShader(const std::string path, GLuint type);
    void link();
    void reloadShaders();
    void use() const;
    GLuint id() const { return id_; }

    void setBool(const std::string& name, bool value) const {
        glProgramUniform1i(id_, location(name), (int)value);
    }
    
    void setInt(const std::string& name, int value) const {
        glProgramUniform1i(id_, location(name), value);
    }

    void setFloat(const std::string& name, float value) const {
        glProgramUniform1f(id_, location(name), value);
    }

    void setVec2(const std::string& name, const glm::vec2& value) const {
        glProgramUniform2fv(id_, location(name), 1, &value[0]);
    }

    void setVec2(const std::string& name, float x, float y) const {
        glProgramUniform2f(id_, location(name), x, y);
    }

    void setVec3(const std::string& name, const glm::vec3& value) const {
        glProgramUniform3fv(id_, location(name), 1, &value[0]);
    }

    void setVec3(const std::string& name, float x, float y, float z) const {
        glProgramUniform3f(id_, location(name), x, y, z);
    }

    void setVec4(const std::string& name, const glm::vec4& value) const {
        glProgramUniform4fv(id_, location(name), 1, &value[0]);
    }

    void setVec4(const std::string& name, float x, float y, float z, float w) const {
        glProgramUniform4f(id_, location(name), x, y, z, w);
    }

    void setMat2(const std::string& name, const glm::mat2& mat) const {
        glProgramUniformMatrix2fv(id_, location(name), 1, GL_FALSE, &mat[0][0]);
    }

    void setMat3(const std::string& name, const glm::mat3& mat) const {
        glProgramUniformMatrix3fv(id_, location(name), 1, GL_FALSE, &mat[0][0]);
    }

    void setMat4(const std::string& name, const glm::mat4& mat) const {
        glProgramUniformMatrix4fv(id_, location(name), 1, GL_FALSE, glm::value_ptr(mat));
    }

    void setVec4Array(const std::string& name, const glm::vec4* values, int n) const {
        glProgramUniform4fv(id_, location(name), n, glm::value_ptr(*values));
    }

    void setFloatArray(const std::string& name, const float* values, int n) const {
        glProgramUniform1fv(id_, location(name), n, values);
    }
};