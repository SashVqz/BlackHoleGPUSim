#pragma once

#include <string>
#include <GL/glew.h>
#include <glm/glm.hpp>

class Shader {
public:
    GLuint ID;

    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    Shader(const std::string& computePath);
    void use();
    void setMat4(const std::string& name, const glm::mat4& mat);

private:
    static void checkCompileErrors(GLuint shader, std::string type);
    static std::string loadShaderSource(const std::string& path);
};