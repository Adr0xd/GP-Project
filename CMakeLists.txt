cmake_minimum_required(VERSION 3.20)
project(Project CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Homebrew on Apple silicon installs into /opt/homebrew, older setups into /usr/local
include_directories(/opt/homebrew/include /usr/local/include)
link_directories(/opt/homebrew/lib /usr/local/lib)

add_executable(Project
        src/main.cpp

        # engine: template classes (+ Camera, FrameTimer)
        src/engine/Window.cpp
        src/engine/Shader.cpp
        src/engine/Camera.cpp
        src/engine/Mesh.cpp
        src/engine/Model3D.cpp
        src/engine/FrameTimer.cpp

        # scene: what is in the world and how it is lit
        src/scene/Scene.cpp
        src/scene/Lighting.cpp

        # animation
        src/animation/BezierCurve.cpp
        src/animation/CameraAnimator.cpp

        # debug helpers
        src/debug/DebugDraw.cpp
        src/debug/Telemetry.cpp

        # third-party loaders
        external/tiny_obj_loader.cpp
        external/stb_image.cpp
        src/scene/ShadowMap.cpp
        src/scene/ShadowMap.h

        #skybox
        src/engine/SkyBox.cpp
)

# #include "engine/Camera.hpp" etc. are relative to src/, the loaders live in external/
target_include_directories(Project PRIVATE src external)

target_compile_definitions(Project PRIVATE
        GLM_ENABLE_EXPERIMENTAL                  # needed for <glm/gtx/...>
        PROJECT_ROOT="${CMAKE_SOURCE_DIR}"       # main() switches to this folder at startup
)

if(APPLE)
    target_link_libraries(Project PRIVATE glfw "-framework OpenGL")
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(Project PRIVATE glfw GLEW OpenGL::GL)
endif()

target_compile_options(Project PRIVATE -Wall -Wextra -Wshadow)
