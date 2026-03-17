#include "Shader.h"

#include <glad/glad.h>
#include <iostream>

Shader::~Shader() {
    destroy();
}

unsigned int Shader::compile(unsigned int type, const char* src) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader, 2048, nullptr, log);
        std::cerr << "Shader compile error:\n" << log << "\n";
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

unsigned int Shader::link(unsigned int vs, unsigned int fs) {
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    int ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(prog, 2048, nullptr, log);
        std::cerr << "Program link error:\n" << log << "\n";
        glDeleteProgram(prog);
        return 0;
    }

    return prog;
}

bool Shader::loadFromSource(const char* vsSrc, const char* fsSrc) {
    destroy();

    unsigned int vs = compile(GL_VERTEX_SHADER, vsSrc);
    unsigned int fs = compile(GL_FRAGMENT_SHADER, fsSrc);

    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    program = link(vs, fs);

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program != 0;
}

void Shader::destroy() {
    if (program) {
        glDeleteProgram(program);
        program = 0;
    }
}

void Shader::use() const {
    if (program) {
        glUseProgram(program);
    }
}

int Shader::getUniformLocation(const char* name) const {
    if (!program) return -1;
    return glGetUniformLocation(program, name);
}

void Shader::setMat4(const char* name, const glm::mat4& m) const {
    int loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniformMatrix4fv(loc, 1, GL_FALSE, &m[0][0]);
    }
}

void Shader::setVec3(const char* name, const glm::vec3& v) const {
    int loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform3fv(loc, 1, &v[0]);
    }
}

void Shader::setVec4(const char* name, const glm::vec4& v) const {
    int loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform4fv(loc, 1, &v[0]);
    }
}

void Shader::setFloat(const char* name, float x) const {
    int loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform1f(loc, x);
    }
}