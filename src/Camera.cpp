#include "Camera.h"
#include "structs.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Camera::Camera(int width, int height) : WIDTH(width), HEIGHT(height) {

}

void Camera::init() {
    glGenBuffers(1, &uboCamera);
    glBindBuffer(GL_UNIFORM_BUFFER, uboCamera);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(CameraData), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, uboCamera); // binding = 1 matches shader
}

void Camera::update() {
    target = glm::vec3(0.0f, 0.0f, 0.0f);
    moving = dragging || panning;
}

glm::vec3 Camera::getPosition() const {
    float clampedElevation = glm::clamp(elevation, 0.01f, static_cast<float>(M_PI) - 0.01f);

    return glm::vec3(
        radius * sin(clampedElevation) * cos(azimuth),
        radius * cos(clampedElevation),
        radius * sin(clampedElevation) * sin(azimuth)
    );
}

void Camera::updateUBO() {
    CameraData data;
    glm::vec3 pos = getPosition();
    glm::vec3 fwd = glm::normalize(target - pos);
    glm::vec3 up = glm::vec3(0.0, 1.0, 0.0);
    glm::vec3 right = glm::normalize(glm::cross(fwd, up));
    up = glm::cross(right, fwd);

    data.camPos = pos;
    data.camRight = right;
    data.camUp = up;
    data.camForward = fwd;
    data.tanHalfFov = tan(glm::radians(60.0f * 0.5f));
    data.aspect = static_cast<float>(WIDTH) / static_cast<float>(HEIGHT);
    data.moving = moving;

    glBindBuffer(GL_UNIFORM_BUFFER, uboCamera);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(CameraData), &data);
}

void Camera::processMouseMove(double x, double y) {
    float dx = static_cast<float>(x - lastX);
    float dy = static_cast<float>(y - lastY);

    if (dragging) {
        azimuth   += dx * orbitSpeed;
        elevation -= dy * orbitSpeed;
        elevation = glm::clamp(elevation, 0.01f, static_cast<float>(M_PI) - 0.01f);
    }

    lastX = x;
    lastY = y;
}

void Camera::processMouseButton(int button, int action, int mods, GLFWwindow* win) {
    if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_MIDDLE) {
        if (action == GLFW_PRESS) {
            dragging = true;
            glfwGetCursorPos(win, &lastX, &lastY);
        } else if (action == GLFW_RELEASE) {
            dragging = false;
        }
    }

    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            gravityOn = true;
        } else if (action == GLFW_RELEASE) {
            gravityOn = false;
        }
    }
}

void Camera::processScroll(double xoffset, double yoffset) {
    radius -= yoffset * zoomSpeed;
    radius = glm::clamp(radius, minRadius, maxRadius);
}

void Camera::processKey(int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS && key == GLFW_KEY_G) {
        gravityOn = !gravityOn;
        std::cout << "[INFO] Gravity turned " << (gravityOn ? "ON" : "OFF") << std::endl;
    }
}