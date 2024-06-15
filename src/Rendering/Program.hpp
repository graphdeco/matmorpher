#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <string>
#include <map>
#include <filesystem>
#include <iostream>
#include <utility>
#include <functional>

#include "Texture.hpp"
#include "FBO.hpp"
#include "Utils/Common.hpp"

namespace fs = std::filesystem;


class Shader
{
public:
    Shader(const fs::path& path, GLenum type);
    ~Shader();
    GLenum type() const { return type_; }
    fs::path path() const { return path_; }
    GLuint id() const { return shader_id_; }

    std::string info_log() const;

    static SPtr<Shader> vert(const fs::path& path);
    static SPtr<Shader> frag(const fs::path& path);
    static SPtr<Shader> tese(const fs::path& path);
    static SPtr<Shader> tesc(const fs::path& path);
    static SPtr<Shader> geom(const fs::path& path);
    static SPtr<Shader> comp(const fs::path& path);

private:
    GLenum type_;
    fs::path path_;
    GLuint shader_id_;
};


class Program;
class Texture2D;

class Uniform
{
public:
    Uniform(Program& program, GLuint index);
    Program& program() const { return program_; }
    GLint size() const { return size_; }
    GLenum type() const { return type_; }
    std::string name() const { return name_; }
    GLuint location() const { return location_; }

    template<typename T>
    Uniform& operator=(T&& value) {
        set_to(value);
        return *this;
    }

    friend std::ostream& operator<<(std::ostream& os, const Uniform& u);

private:
    Program& program_;
    GLint size_;
    GLenum type_;
    std::string name_;
    GLuint location_;

    void assert_type(GLenum type) const;
    void assert_any_type(std::initializer_list<GLenum> types) const;

    void set_to(const GLfloat value);
    void set_to(const GLint value);
    void set_to(const bool value);
    void set_to(const glm::vec2 vec);
    void set_to(const glm::vec3 vec);
    void set_to(const glm::vec4 vec);
    void set_to(const glm::mat2 mat);
    void set_to(const glm::mat3 mat);
    void set_to(const glm::mat4 mat);

    template<typename T>
    void set_to(const std::vector<T>& values) {
        if(values.size() > size()) {
            ERROR("Array size out of range for uniform.");
        }
        set_to(values.data(), values.size());
    }

    void set_to(const GLfloat* values, GLsizei count);
    void set_to(const GLint* values, GLsizei count);
    void set_to(const glm::vec3* values, GLsizei count);
};


class Attribute
{
public:
    Attribute(Program& program, GLuint index);
    Program& program() const { return program_; }
    GLint size() const { return size_; }
    GLenum type() const { return type_; }
    std::string name() const { return name_; }
    GLuint location() const { return location_; }

    friend std::ostream& operator<<(std::ostream& os, const Attribute& a);

private:
    Program& program_;
    GLint size_;
    GLenum type_;
    std::string name_;
    GLuint location_;

    void assert_type(GLenum type) const;
};


class Program
{
public:
    using Callback = std::function<void(void)>;
    using CallbackRef = std::vector<Callback>::iterator;

    Program(const std::vector<SPtr<Shader>>& shaders);
    ~Program();
    GLuint id() const { return program_id_; }

    Uniform& operator[](const std::string& name) const;
    Attribute& attribute(const std::string& name) const;
    bool has_uniform(const std::string& name) const;

    std::string info_log() const;
    void reload();
    CallbackRef reload_callback(const Callback& fn);
    void remove_callback(const CallbackRef& cb_ref);
    void on_reload();
    void use() const;

    static void reload_active_programs();

private:
    GLuint program_id_;
    std::vector<std::pair<fs::path, GLenum>> shaders_info_;
    std::map<std::string, SPtr<Uniform>> uniforms_;
    std::map<std::string, SPtr<Attribute>> attribs_;
    std::vector<Callback> on_reload_;

    void link(const std::vector<SPtr<Shader>>& shaders);

    static std::map<GLuint, Program*> active_programs_;
};
