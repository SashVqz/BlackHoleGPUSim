#include "Engine.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <chrono>
#include <cmath>
#include <algorithm>

void checkGLError(const std::string& call) {
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) {
        std::cerr << "OpenGL error (" << call << "): " << err << std::endl;
    }
}

Engine::Engine(int width, int height) :
    WIDTH(width), HEIGHT(height),
    camera(width, height) {

    initGLFW();
    initGL();

    camera.init();

    try {
        initShaders();
    } catch (const std::runtime_error& e) {
        std::cerr << "Error during shader initialization: " << e.what() << std::endl;
        glfwTerminate();
        exit(EXIT_FAILURE);
    }

    initQuad();
    initUBOs();
    setupCallbacks();

    objects.push_back({ glm::vec4(4e11f, 0.0f, 0.0f, 4e10f) , glm::vec4(1,1,0,1), 1.98892e30f, glm::vec3(0.0f), 0.0f });
    objects.push_back({ glm::vec4(0.0f, 0.0f, 4e11f, 4e10f) , glm::vec4(1,0,0,1), 1.98892e30f, glm::vec3(0.0f), 0.0f });
    objects.push_back({ glm::vec4(0.0f, 0.0f, 0.0f, SagA.r_s) , glm::vec4(0,0,0,1), SagA.mass, glm::vec3(0.0f), 0.0f });
}

Engine::~Engine() {
    delete renderShader;
    delete fullscreenShader;
    delete computeShader;
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Engine::initGLFW() {
    if (!glfwInit()) {
        std::cerr << "GLFW init failed\n";
        exit(EXIT_FAILURE);
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    window = glfwCreateWindow(WIDTH, HEIGHT, "Black Hole", nullptr, nullptr);

    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        exit(EXIT_FAILURE);
    }

    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();

    if (glewErr != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW: " << (const char*)glewGetErrorString(glewErr) << "\n";
        glfwTerminate();
        exit(EXIT_FAILURE);
    }

    std::cout << "OpenGL " << glGetString(GL_VERSION) << "\n";
}

void Engine::initGL() {
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    checkGLError("initGL - start");

    glGenVertexArrays(1, &gridVAO);
    glGenBuffers(1, &gridVBO);
    glGenBuffers(1, &gridEBO);

    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    glGenTextures(1, &texture);

    glGenBuffers(1, &uboCamera);
    glGenBuffers(1, &diskUBO);
    glGenBuffers(1, &objectsUBO);

    glBindVertexArray(gridVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gridEBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glBindVertexArray(0);

    checkGLError("initGL - end");
}

void Engine::setupCallbacks() {
    glfwSetWindowUserPointer(window, this);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);
}

void Engine::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
    if (engine) engine->camera.processMouseButton(button, action, mods, window);
}

void Engine::cursorPosCallback(GLFWwindow* window, double x, double y) {
    Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
    if (engine) engine->camera.processMouseMove(x, y);
}

void Engine::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
    if (engine) engine->camera.processScroll(xoffset, yoffset);
}

void Engine::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
    if (engine) engine->camera.processKey(key, scancode, action, mods);
}

void Engine::initShaders() {
    renderShader = new Shader("shaders/grid.vert", "shaders/grid.frag");
    fullscreenShader = new Shader("shaders/fullscreen.vert", "shaders/fullscreen.frag");
    computeShader = new Shader("shaders/geodesic.comp");
    checkGLError("initShaders");
}

void Engine::initUBOs() {
    glBindBuffer(GL_UNIFORM_BUFFER, diskUBO);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(float) * 4, nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 2, diskUBO);
    checkGLError("initUBOs - Disk");

    glBindBuffer(GL_UNIFORM_BUFFER, objectsUBO);
    GLsizeiptr objUBOSize = sizeof(int) + 3 * sizeof(float) + 16 * (sizeof(glm::vec4) + sizeof(glm::vec4)) + 16 * sizeof(float);
    glBufferData(GL_UNIFORM_BUFFER, objUBOSize, nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 3, objectsUBO);
    checkGLError("initUBOs - Objects");
}

void Engine::initQuad() {
    float quadVertices[] = {
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
        1.0f, -1.0f,  1.0f, 0.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
        1.0f, -1.0f,  1.0f, 0.0f,
        1.0f,  1.0f,  1.0f, 1.0f
    };

    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    checkGLError("initQuad - VBO/VAO setup");

    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, WIDTH, HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    checkGLError("initQuad - Texture setup");
}

void Engine::generateGrid() {
    const int gridSize = 25;
    const float spacing = 1e10f;

    std::vector<glm::vec3> vertices;
    std::vector<GLuint> indices;

    for (int z = 0; z <= gridSize; ++z) {
        for (int x = 0; x <= gridSize; ++x) {
            float worldX = (x - gridSize / 2) * spacing;
            float worldZ = (z - gridSize / 2) * spacing;
            float y = 0.0f;

            for (const auto& obj : objects) {
                glm::vec3 objPos = glm::vec3(obj.posRadius);
                double mass = obj.mass;
                double r_s = 2.0 * G_GRAV * mass / (C_LIGHT * C_LIGHT);
                double dx = worldX - objPos.x;
                double dz = worldZ - objPos.z;
                double dist = sqrt(dx * dx + dz * dz);

                if (dist > r_s) {
                    double deltaY = 2.0 * sqrt(r_s * (dist - r_s));
                    y += static_cast<float>(deltaY) - 3e10f;
                } else {
                    y += 2.0f * static_cast<float>(sqrt(r_s * r_s)) - 3e10f;
                }
            }
            vertices.emplace_back(worldX, y, worldZ);
        }
    }

    for (int z = 0; z < gridSize; ++z) {
        for (int x = 0; x < gridSize; ++x) {
            int i = z * (gridSize + 1) + x;
            indices.push_back(i);
            indices.push_back(i + 1);
            indices.push_back(i);
            indices.push_back(i + gridSize + 1);
        }
    }

    glBindVertexArray(gridVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gridEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
    glBindVertexArray(0);

    gridIndexCount = static_cast<int>(indices.size());
    checkGLError("generateGrid");
}

void Engine::drawGrid(const glm::mat4& viewProj) {
    if (gridIndexCount == 0) return;

    renderShader->use();
    renderShader->setMat4("viewProj", viewProj);
    glBindVertexArray(gridVAO);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDrawElements(GL_LINES, gridIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);

    checkGLError("drawGrid");
}

void Engine::dispatchCompute() {
    int cw = camera.moving ? 200 : 200;
    int ch = camera.moving ? 150 : 150;

    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, cw, ch, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    computeShader->use();
    uploadCameraUBO();
    uploadDiskUBO();
    uploadObjectsUBO();

    glBindImageTexture(0, texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    GLuint groupsX = static_cast<GLuint>(std::ceil(cw / 16.0f));
    GLuint groupsY = static_cast<GLuint>(std::ceil(ch / 16.0f));
    glDispatchCompute(groupsX, groupsY, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    checkGLError("dispatchCompute");
}

void Engine::drawFullScreenQuad() {
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    fullscreenShader->use();
    glBindVertexArray(quadVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(fullscreenShader->ID, "screenTexture"), 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    checkGLError("drawFullScreenQuad");
}

void Engine::uploadCameraUBO() {
    camera.updateUBO();
    checkGLError("uploadCameraUBO");
}

void Engine::uploadObjectsUBO() {
    struct UBOData {
        int  numObjects;
        float _pad0, _pad1, _pad2;
        glm::vec4 posRadius[16];
        glm::vec4 color[16];
        float mass[16];
    } data;

    size_t count = std::min(objects.size(), size_t(16));
    data.numObjects = static_cast<int>(count);

    for (size_t i = 0; i < count; ++i) {
        data.posRadius[i] = objects[i].posRadius;
        data.color[i] = objects[i].color;
        data.mass[i] = objects[i].mass;
    }

    glBindBuffer(GL_UNIFORM_BUFFER, objectsUBO);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(data), &data);
    checkGLError("uploadObjectsUBO");
}

void Engine::uploadDiskUBO() {
    float r1 = SagA.r_s * 2.2f;
    float r2 = SagA.r_s * 5.2f;
    float num = 2.0f;
    float thickness = 1e9f;
    float diskData[4] = { r1, r2, num, thickness };

    glBindBuffer(GL_UNIFORM_BUFFER, diskUBO);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(diskData), diskData);

    checkGLError("uploadDiskUBO");
}

void Engine::updatePhysics() {
    for (auto& obj : objects) {
        for (auto& obj2 : objects) {
            if (&obj == &obj2) continue;
            float dx = obj2.posRadius.x - obj.posRadius.x;
            float dy = obj2.posRadius.y - obj.posRadius.y;
            float dz = obj2.posRadius.z - obj.posRadius.z;
            float distance = sqrt(dx * dx + dy * dy + dz * dz);

            if (distance > 0) {
                glm::vec3 direction = glm::normalize(glm::vec3(dx, dy, dz));
                float Gforce = (static_cast<float>(G_GRAV) * obj.mass * obj2.mass) / (distance * distance);
                float acc1 = Gforce / obj.mass;
                glm::vec3 acc = glm::vec3(direction.x * acc1, direction.y * acc1, direction.z * acc1);

                if (camera.gravityOn) {
                    obj.velocity += acc;
                    obj.posRadius.x += obj.velocity.x;
                    obj.posRadius.y += obj.velocity.y;
                    obj.posRadius.z += obj.velocity.z;
                }
            }
        }
    }
}

void Engine::run() {
    while (!glfwWindowShouldClose(window)) {
        updatePhysics();
        camera.update();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        generateGrid();

        glm::mat4 view = glm::lookAt(camera.getPosition(), camera.target, glm::vec3(0, 1, 0));
        glm::mat4 proj = glm::perspective(glm::radians(60.0f), static_cast<float>(WIDTH) / static_cast<float>(HEIGHT), 1e9f, 1e14f);
        glm::mat4 viewProj = proj * view;
        drawGrid(viewProj);

        dispatchCompute();

        drawFullScreenQuad();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}