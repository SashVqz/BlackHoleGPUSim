#pragma once

#include <glm/glm.hpp>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "structs.h"

class Camera {
public:
    glm::vec3 target = glm::vec3(0.0f, 0.0f, 0.0f);
    float radius = 6.34194e10f;
    float minRadius = 1e10f, maxRadius = 1e12f;
    float azimuth = 0.0f;
    float elevation = 1.57079632679f;
    float orbitSpeed = 0.01f;
    double zoomSpeed = 25e9f;
    bool dragging = false;
    bool panning = false;
    bool moving = false;
    double lastX = 0.0, lastY = 0.0;
    bool gravityOn = false;

    int WIDTH, HEIGHT;
    GLuint uboCamera = 0;

    Camera(int width, int height);

    void init();

    void processMouseMove(double x, double y);
    void processMouseButton(int button, int action, int mods, GLFWwindow* win);
    void processScroll(double xoffset, double yoffset);
    void processKey(int key, int scancode, int action, int mods);

    void update();
    void updateUBO();

    [[nodiscard]] glm::vec3 getPosition() const;
};