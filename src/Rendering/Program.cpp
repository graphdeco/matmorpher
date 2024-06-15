#define DEBUG

#include <filesystem>
#include <string>
#include <map>
#include <iostream>
#include <memory>
#include <fstream>
#include <sstream>
#include <vector>
#include <optional>
#include <functional>

#include "Program.hpp"
#include "Mesh.hpp"
#include "Texture.hpp"
#include "FBO.hpp"
#include "Utils/Common.hpp"


static std::string shader_type_name(GLenum type);
static std::string glsl_type_name(GLenum type);


Shader::Shader(const std::filesystem::path& path, GLenum type)
: type_(type), path_(path)
{
    std::ifstream file(path);
    if(file.fail()) {
        ERROR("Failed to open shader file " + path.string());
    }
    std::stringstream stream;
    stream << file.rdbuf();
    std::string source = stream.str();
    const char* c_str = source.c_str();
    
    shader_id_ = glCreateShader(type_);
    glShaderSource(shader_id_, 1, &c_str, NULL);
    glCompileShader(shader_id_);
    
    GLint success;
    glGetShaderiv(shader_id_, GL_COMPILE_STATUS, &success);
    if (!success) {
        std::cerr << "ERROR::" << shader_type_name(type_) << "::COMPILATION_FAILED"
                << std::endl
                << info_log() << std::endl;
        ERROR("Shader compilation failed.");
    } else {
        std::cout << "Loaded shader " << shader_id_
            << " from " << path << std::endl;
    }
}

Shader::~Shader() {
    glDeleteShader(shader_id_);
    std::cout << "Deleted shader " << shader_id_ << std::endl;
}

std::string Shader::info_log() const {
    GLint log_length;
    glGetShaderiv(shader_id_, GL_INFO_LOG_LENGTH, &log_length);
    std::vector<GLchar> info_log(log_length);
    glGetShaderInfoLog(shader_id_, log_length, NULL, info_log.data());
    return std::string(info_log.begin(), info_log.end());
}


SPtr<Shader> Shader::vert(const fs::path& path) {
    return std::make_shared<Shader>(path, GL_VERTEX_SHADER);
}

SPtr<Shader> Shader::frag(const fs::path& path) {
    return std::make_shared<Shader>(path, GL_FRAGMENT_SHADER);
}

SPtr<Shader> Shader::tese(const fs::path& path) {
    return std::make_shared<Shader>(path, GL_TESS_EVALUATION_SHADER);
}

SPtr<Shader> Shader::tesc(const fs::path& path) {
    return std::make_shared<Shader>(path, GL_TESS_CONTROL_SHADER);
}

SPtr<Shader> Shader::geom(const fs::path& path) {
    return std::make_shared<Shader>(path, GL_GEOMETRY_SHADER);
}

SPtr<Shader> Shader::comp(const fs::path& path) {
    return std::make_shared<Shader>(path, GL_COMPUTE_SHADER);
}




std::map<GLuint, Program*> Program::active_programs_;


Program::Program(const std::vector<SPtr<Shader>>& shaders) {
    program_id_ = glCreateProgram();
    std::cout << "Created program " << program_id_ << std::endl;

    for(const SPtr<Shader>& shader : shaders) {
        auto infos = std::make_pair(shader->path(), shader->type());
        shaders_info_.push_back(infos);
    }

    link(shaders);

    Program::active_programs_[program_id_] = this;
}

void Program::use() const {
    glUseProgram(program_id_);
}

void Program::link(const std::vector<SPtr<Shader>>& shaders) {
    for(const SPtr<Shader>& shader : shaders) {
        glAttachShader(program_id_, shader->id());
    }

    glLinkProgram(program_id_);

    GLint success;
    glGetProgramiv(program_id_, GL_LINK_STATUS, &success);
    if (!success) {
        std::cerr << "ERROR::PROGRAM::LINKING_FAILED\n"
            << info_log() << std::endl;
        ERROR("Failed to link program.");
    }

    GLint count;
    glGetProgramiv(program_id_, GL_ACTIVE_UNIFORMS, &count);
    std::cout << "Active uniforms: " << count << std::endl;
    for (GLint i = 0; i < count; i++) {
        auto uniform = std::make_shared<Uniform>(*this, (GLuint)i);
        uniforms_[uniform->name()] = uniform;
    }
    glGetProgramiv(program_id_, GL_ACTIVE_ATTRIBUTES, &count);
    std::cout << "Active attributes: " << count << std::endl;
    for (GLint i = 0; i < count; i++) {
        auto attrib = std::make_shared<Attribute>(*this, (GLuint)i);
        attribs_[attrib->name()] = attrib;
    }

    for(const SPtr<Shader>& shader : shaders) {
        glDetachShader(program_id_, shader->id());
    }
}

void Program::reload() {
    std::cout << "Reloading program " << program_id_ << std::endl;
    
    uniforms_.clear();
    attribs_.clear();
    glDeleteProgram(program_id_);

    program_id_ = glCreateProgram();

    std::vector<SPtr<Shader>> shaders;
    for(const auto& [path, type] : shaders_info_) {
        SPtr<Shader> shader = std::make_shared<Shader>(path, type);
        shaders.push_back(shader);
    }

    link(shaders);

    on_reload();
}

Program::CallbackRef Program::reload_callback(const Program::Callback& fn) {
    on_reload_.push_back(fn);
    auto end = on_reload_.end();
    return --end;
}

void Program::remove_callback(const Program::CallbackRef& cb_ref) {
    on_reload_.erase(cb_ref);
}

void Program::on_reload() {
    for(const auto& fn : on_reload_) {
        fn();
    }
}

void Program::reload_active_programs() {
    for(auto [_, prog] : Program::active_programs_) {
        prog->reload();
    }
}

Program::~Program() {
    Program::active_programs_.erase(program_id_);
    glDeleteProgram(program_id_);
    std::cout << "Deleted program " << program_id_ << std::endl;
}

std::string Program::info_log() const {
    GLint log_length;
    glGetProgramiv(program_id_, GL_INFO_LOG_LENGTH, &log_length);
    std::vector<GLchar> info_log(log_length);
    glGetProgramInfoLog(program_id_, log_length, NULL, info_log.data());
    return std::string(info_log.begin(), info_log.end());
}

Uniform& Program::operator[](const std::string& name) const {
    if(uniforms_.find(name) == uniforms_.end()) {
        ERROR("No uniform named \"" + name + "\"");
    }
    return *uniforms_.at(name);
}

Attribute& Program::attribute(const std::string& name) const {
    if(attribs_.find(name) == attribs_.end()) {
        ERROR("No attribute named \"" + name + "\"");
    }
    return *attribs_.at(name);
}

bool Program::has_uniform(const std::string& name) const {
    return uniforms_.find(name) != uniforms_.end();
}

Attribute::Attribute(Program& program, GLuint index)
: program_(program) {
    GLint max_length;
    glGetProgramiv(program_.id(), GL_ACTIVE_ATTRIBUTE_MAX_LENGTH, &max_length);
    std::vector<GLchar> name_buf(max_length);
    GLsizei name_length;
    glGetActiveAttrib(program_.id(), index, max_length, &name_length, &size_, &type_, name_buf.data());
    name_.assign(name_buf.begin(), name_buf.begin() + name_length);
    location_ = glGetAttribLocation(program_.id(), name_.c_str());

    std::cout << "Attribute #" << index << ": " << *this << std::endl;
}

Uniform::Uniform(Program& program, GLuint index)
: program_(program) {
    GLint max_length;
    glGetProgramiv(program_.id(), GL_ACTIVE_UNIFORM_MAX_LENGTH, &max_length);
    std::vector<GLchar> name_buf(max_length);
    GLsizei name_length;
    glGetActiveUniform(program_.id(), index, max_length, &name_length, &size_, &type_, name_buf.data());
    name_.assign(name_buf.begin(), name_buf.begin() + name_length);
    name_ = name_.substr(0, name_.find('['));
    location_ = glGetUniformLocation(program_.id(), name_.c_str());

    std::cout << "Uniform #" << index << ": " << *this << std::endl;
}

void Uniform::assert_type(GLenum type) const {
    if(type_ != type) {
        ERROR("Invalid type for uniform (" + name_ + ")");
    }
}

void Uniform::assert_any_type(std::initializer_list<GLenum> types) const {
    for(const auto& type : types) {
        if(type == type_) return;
    }
    ERROR("Invalid type for uniform (" + name_ + ")");
}

void Attribute::assert_type(GLenum type) const {
    if(type_ != type) {
        ERROR("Invalid type for attribute (" + name_ + ")");
    }
}

std::ostream& operator<<(std::ostream& os, const Uniform& u) {
    os << glsl_type_name(u.type_) << " " << u.name_;
    if(u.size_ > 1) {
        os << "[" << u.size_ << "]";
    }
    os << ";";
    return os;
}

std::ostream& operator<<(std::ostream& os, const Attribute& a) {
    os << glsl_type_name(a.type_) << " " << a.name_;
    if(a.size_ > 1) {
        os << "[" << a.size_ << "]";
    }
    os << ";";
    return os;
}


void Uniform::set_to(const GLfloat value) {
    assert_type(GL_FLOAT);
    glProgramUniform1f(program_.id(), location_, value);
}

void Uniform::set_to(const GLint value) {
    assert_any_type({GL_INT, GL_SAMPLER_2D});
    glProgramUniform1i(program_.id(), location_, value);
}

void Uniform::set_to(const bool value) {
    assert_type(GL_BOOL);
    glProgramUniform1i(program_.id(), location_, (GLint)value);
}

void Uniform::set_to(const glm::vec2 vec) {
    assert_type(GL_FLOAT_VEC2);
    glProgramUniform2f(program_.id(), location_, vec.x, vec.y);
}

void Uniform::set_to(const glm::vec3 vec) {
    assert_type(GL_FLOAT_VEC3);
    glProgramUniform3f(program_.id(), location_, vec.x, vec.y, vec.z);
}

void Uniform::set_to(const glm::vec4 vec) {
    assert_type(GL_FLOAT_VEC4);
    glProgramUniform4f(program_.id(), location_, vec.x, vec.y, vec.z, vec.w);
}

void Uniform::set_to(const glm::mat2 mat) {
    assert_type(GL_FLOAT_MAT2);
    glProgramUniformMatrix2fv(program_.id(), location_, 1, GL_FALSE, &mat[0][0]);
}

void Uniform::set_to(const glm::mat3 mat) {
    assert_type(GL_FLOAT_MAT3);
    glProgramUniformMatrix3fv(program_.id(), location_, 1, GL_FALSE, &mat[0][0]);
}

void Uniform::set_to(const glm::mat4 mat) {
    assert_type(GL_FLOAT_MAT4);
    glProgramUniformMatrix4fv(program_.id(), location_, 1, GL_FALSE, &mat[0][0]);
}

void Uniform::set_to(const GLfloat* values, GLsizei count) {
    assert_type(GL_FLOAT);
    glProgramUniform1fv(program_.id(), location_, count, values);
}

void Uniform::set_to(const GLint* values, GLsizei count) {
    assert_any_type({GL_INT, GL_SAMPLER_2D});
    glProgramUniform1iv(program_.id(), location_, count, values);
}

void Uniform::set_to(const glm::vec3* values, GLsizei count) {
    assert_type(GL_FLOAT_VEC3);
    glProgramUniform3fv(program_.id(), location_, count, (GLfloat*)values);
}


static std::string shader_type_name(GLenum type) {
    switch(type) {
    case GL_VERTEX_SHADER: return "VERTEX_SHADER";
    case GL_FRAGMENT_SHADER: return "FRAGMENT_SHADER";
    case GL_TESS_CONTROL_SHADER: return "TESS_CONTROL_SHADER";
    case GL_TESS_EVALUATION_SHADER: return "TESS_EVALUATION_SHADER";
    case GL_GEOMETRY_SHADER: return "GEOMETRY_SHADER";
    case GL_COMPUTE_SHADER: return "COMPUTE_SHADER";
    default:
        return std::to_string(type);
    }
}

static std::string glsl_type_name(GLenum type) {
    switch(type) {
    case GL_FLOAT: return "float";
    case GL_FLOAT_VEC2: return "vec2";
    case GL_FLOAT_VEC3: return "vec3";
    case GL_FLOAT_VEC4: return "vec4";

    case GL_INT: return "int";
    case GL_INT_VEC2: return "ivec2";
    case GL_INT_VEC3: return "ivec3";
    case GL_INT_VEC4: return "ivec4";

    case GL_BOOL: return "bool";
    case GL_BOOL_VEC2: return "bvec2";
    case GL_BOOL_VEC3: return "bvec3";
    case GL_BOOL_VEC4: return "bvec4";

    case GL_FLOAT_MAT2: return "mat2";
    case GL_FLOAT_MAT3: return "mat3";
    case GL_FLOAT_MAT4: return "mat4";
    case GL_FLOAT_MAT2x3: return "mat2x3";
    case GL_FLOAT_MAT2x4: return "mat2x4";
    case GL_FLOAT_MAT3x2: return "mat3x2";
    case GL_FLOAT_MAT3x4: return "mat3x4";
    case GL_FLOAT_MAT4x2: return "mat4x2";
    case GL_FLOAT_MAT4x3: return "mat4x3";

    case GL_SAMPLER_1D: return "sampler1D";
    case GL_SAMPLER_2D: return "sampler2D";
    case GL_SAMPLER_3D: return "sampler3D";

    default:
        return std::to_string(type);
    }
}