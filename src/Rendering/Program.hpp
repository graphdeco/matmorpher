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


/// Loads and compiles a shader; frees it on destruction.
class Shader
{
public:
    /// Loads and creates a shader of the given type from the given file.
    Shader(const fs::path& path, GLenum type);
    ~Shader();
    /// OpenGL shader type
    GLenum type() const { return type_; }
    /// Path where this shader was loaded from.
    fs::path path() const { return path_; }
    /// its OpenGL object id.
    GLuint id() const { return shader_id_; }
    /// Prints the last info log from this shader
    std::string info_log() const;

    /// Loads a vertex shader
    static SPtr<Shader> vert(const fs::path& path);
    /// Loads a fragment shader
    static SPtr<Shader> frag(const fs::path& path);
    /// Loads a tesselation evaluation shader
    static SPtr<Shader> tese(const fs::path& path);
    /// Loads a tesselation control shader
    static SPtr<Shader> tesc(const fs::path& path);
    /// Loads a geometry shader
    static SPtr<Shader> geom(const fs::path& path);
    /// Loads a compute shader
    static SPtr<Shader> comp(const fs::path& path);

private:
    GLenum type_;
    fs::path path_;
    GLuint shader_id_;
};


class Program;
class Texture2D;

/// Represents an active uniform from an active program.
class Uniform
{
public:
    Uniform(Program& program, GLuint index);
    /// The program/pipeline to which this uniform belongs.
    Program& program() const { return program_; }
    /// The number of elements for array uniforms (1 if not an array)
    GLint size() const { return size_; }
    /// OpenGL data type
    GLenum type() const { return type_; }
    /// Name of the uniform variable in the shader
    std::string name() const { return name_; }
    /// Location of the uniform, for setting/getting a value from/to the host.
    GLuint location() const { return location_; }

    /// Automatically tries to set the uniform's value to the passed one,
    /// if the uniform's type and size are compatible.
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


/// Wraps an OpenGL program/shader pipeline.
class Program
{
public:
    using Callback = std::function<void(void)>;
    using CallbackRef = std::vector<Callback>::iterator;

    /// Creates a program with the given shaders.
    Program(const std::vector<SPtr<Shader>>& shaders);
    ~Program();
    /// OpenGL object id.
    GLuint id() const { return program_id_; }

    /// The uniform with the given name
    Uniform& operator[](const std::string& name) const;
    /// The attribute with the given name
    Attribute& attribute(const std::string& name) const;
    /// Returns true if the program has a uniform with the given name
    bool has_uniform(const std::string& name) const;

    /// Prints the last info log from this program
    std::string info_log() const;
    /// Reloads the shaders from their original file and creates a new program.
    void reload();
    /// @brief Add a callback to be called right after the program is reloaded.
    /// @param fn Callback function
    /// @return A pointer to this function that can be used to remove the callback.
    CallbackRef reload_callback(const Callback& fn);
    /// @brief Removes the callback associated with the given pointer
    /// @param cb_ref A pointer to a callback returned by `reload_callback`
    void remove_callback(const CallbackRef& cb_ref);
    /// Calls all the currently bound callbacks
    void on_reload();
    /// Sets this pipeline as being the one currently used for rendering (glUseProgram)
    void use() const;

    /// Reloads all existing active programs.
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
