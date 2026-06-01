#pragma once
#include <glm/glm.hpp>

struct Paddle {
    glm::vec2 position;
    glm::vec2 size;
    float speed;
    glm::vec4 color;

    Paddle(float screenWidth, float screenHeight);
    void reset(float screenWidth, float screenHeight);
    void moveLeft(float dt);
    void moveRight(float dt, float screenWidth);
};
