#pragma once

#include <glm/glm.hpp>

inline constexpr double C_LIGHT = 299792458.0;
inline constexpr double G_GRAV = 6.67430e-11;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct DiskData {
    float disk_r1;
    float disk_r2;
    float disk_num;
    float thickness;
};

struct Body {
    glm::vec4 posRadius;
    glm::vec4 color;
    float mass;
    glm::vec3 velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    float r_s = 0.0f;
};

struct CameraData {
    glm::vec3 camPos;
    float _pad0;
    glm::vec3 camRight;
    float _pad1;
    glm::vec3 camUp;
    float _pad2;
    glm::vec3 camForward;
    float _pad3;
    float tanHalfFov;
    float aspect;
    bool moving;
    int _pad4;
};