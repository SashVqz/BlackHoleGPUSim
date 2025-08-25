cmake_minimum_required(VERSION 3.21)
project(BlackHoleSim)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

set(DEPS
        glfw
        GLEW::GLEW
        glm::glm
        OpenGL::GL
)

if(WIN32)
    list(APPEND DEPS opengl32)
elseif(UNIX AND NOT APPLE)
    list(APPEND DEPS ${CMAKE_DL_LIBS})
endif()

add_executable(BlackHole3D
        src/main.cpp
        src/Engine.cpp
        src/Shader.cpp
        src/Camera.cpp
        src/BlackHole.cpp
)

target_link_libraries(BlackHole3D PRIVATE ${DEPS})
target_include_directories(BlackHole3D PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

set(SHADERS_DIR ${CMAKE_SOURCE_DIR}/shaders)

file(GLOB cmake-build-debug/shaders
        "${SHADERS_DIR}/grid.vert"
        "${SHADERS_DIR}/grid.frag"
        "${SHADERS_DIR}/geodesic.comp"
)

foreach(shader ${SHADERS})
    add_custom_command(TARGET BlackHole3D POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${shader}"
            $<TARGET_FILE_DIR:BlackHole3D>
    )
endforeach()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(BlackHole3D PRIVATE DEBUG)
endif()