cmake_minimum_required(VERSION 3.16)
project(Breakout VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        0.9.9.8
)
FetchContent_MakeAvailable(glm)

# GLAD (소스 파일 직접 포함)
add_library(glad STATIC
    external/glad/src/glad.c
)
target_include_directories(glad PUBLIC external/glad/include)

# 소스 파일
set(SOURCES
    src/main.cpp
    src/game.cpp
    src/shader.cpp
    src/sprite_renderer.cpp
    src/ball.cpp
    src/paddle.cpp
    src/brick.cpp
    src/game_level.cpp
)

add_executable(breakout ${SOURCES})

target_include_directories(breakout PRIVATE src)
target_link_libraries(breakout PRIVATE glfw glad glm::glm)

if(UNIX)
    target_link_libraries(breakout PRIVATE dl)
endif()
