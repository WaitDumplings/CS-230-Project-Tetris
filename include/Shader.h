#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    bool loadFromSource(const char* vsSrc, const char* fsSrc);
    void destroy();

    void use() const;
    unsigned int id() const { return program; }
    bool valid() const { return program != 0; }

    void setMat4(const char* name, const glm::mat4& m) const;
    void setVec3(const char* name, const glm::vec3& v) const;
    void setVec4(const char* name, const glm::vec4& v) const;
    void setFloat(const char* name, float x) const;

private:
    unsigned int program = 0;

    static unsigned int compile(unsigned int type, const char* src);
    static unsigned int link(unsigned int vs, unsigned int fs);
    int getUniformLocation(const char* name) const;
};