#pragma once

#include <glm/glm.hpp>
#include "structs.h"

struct BlackHole {
    glm::vec3 position;
    double mass;
    double radius;
    double r_s;

    BlackHole(glm::vec3 pos, double m) : position(pos), mass(m) {
        r_s = 2.0 * G_GRAV * mass / (C_LIGHT * C_LIGHT);
    }

    bool Intercept(float px, float py, float pz) const {
        double dx = double(px) - double(position.x);
        double dy = double(py) - double(position.y);
        double dz = double(pz) - double(position.z);
        double dist2 = dx * dx + dy * dy + dz * dz;
        return dist2 < r_s * r_s;
    }
};

const BlackHole SagA(glm::vec3(0.0f, 0.0f, 0.0f), 8.54e36);