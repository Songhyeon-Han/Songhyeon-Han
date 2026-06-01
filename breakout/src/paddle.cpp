#include "paddle.h"

Paddle::Paddle(float screenWidth, float screenHeight)
    : size(120.0f, 20.0f), speed(500.0f), color(0.2f, 0.6f, 1.0f, 1.0f) {
    reset(screenWidth, screenHeight);
}

void Paddle::reset(float screenWidth, float screenHeight) {
    position = glm::vec2((screenWidth - size.x) / 2.0f, screenHeight - 40.0f);
}

void Paddle::moveLeft(float dt) {
    position.x -= speed * dt;
    if (position.x < 0.0f) position.x = 0.0f;
}

void Paddle::moveRight(float dt, float screenWidth) {
    position.x += speed * dt;
    if (position.x + size.x > screenWidth) position.x = screenWidth - size.x;
}
