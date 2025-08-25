#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vector>
#include "Shader.h"
#include "Camera.h"
#include "structs.h"

class Engine {
public:
    Engine(int width, int height);
    ~Engine();
    void run();

private:
    void initGLFW();
    void initGL();
    void initShaders();
    void initUBOs();
    void initQuad();
    void setupCallbacks();

    void generateGrid();
    void drawGrid(const glm::mat4& viewProj);
    void dispatchCompute();
    void drawFullScreenQuad();
    void uploadCameraUBO();
    void uploadObjectsUBO();
    void uploadDiskUBO();
    void updatePhysics();

    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void cursorPosCallback(GLFWwindow* window, double x, double y);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

private:
    Shader* fullscreenShader;
    GLFWwindow* window;
    int WIDTH, HEIGHT;
    Shader* renderShader;
    Shader* computeShader;
    Camera camera;

    GLuint quadVAO = 0;
    GLuint quadVBO = 0;
    GLuint texture = 0;

    GLuint gridVAO = 0;
    GLuint gridVBO = 0;
    GLuint gridEBO = 0;
    size_t gridIndexCount = 0;

    GLuint uboCamera = 0;
    GLuint diskUBO = 0;
    GLuint objectsUBO = 0;

    std::vector<Body> objects;
    Body SagA = { glm::vec4(0.0f, 0.0f, 0.0f, 0.0f), glm::vec4(0,0,0,1), 4.1e6 * 1.98892e30, glm::vec3(0.0f), 1.2e10f };
};