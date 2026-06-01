#include "ball.h"
#include <cmath>
#include <algorithm>

Ball::Ball(const Paddle& paddle)
    : radius(10.0f), stuck(true), color(1.0f, 1.0f, 1.0f, 1.0f) {
    reset(paddle);
}

void Ball::reset(const Paddle& paddle) {
    stuck = true;
    velocity = glm::vec2(150.0f, -350.0f);
    position = glm::vec2(
        paddle.position.x + paddle.size.x / 2.0f - radius,
        paddle.position.y - radius * 2.0f
    );
}

void Ball::update(float dt, float screenWidth, float screenHeight) {
    if (stuck) return;

    position += velocity * dt;

    // 좌우 벽 반사
    if (position.x <= 0.0f) {
        velocity.x = std::abs(velocity.x);
        position.x = 0.0f;
    } else if (position.x + radius * 2.0f >= screenWidth) {
        velocity.x = -std::abs(velocity.x);
        position.x = screenWidth - radius * 2.0f;
    }

    // 위쪽 벽 반사
    if (position.y <= 0.0f) {
        velocity.y = std::abs(velocity.y);
        position.y = 0.0f;
    }
}

bool Ball::collidesWith(glm::vec2 rectPos, glm::vec2 rectSize) const {
    // 원과 AABB 충돌 감지
    glm::vec2 center = position + glm::vec2(radius);
    glm::vec2 halfExtents = rectSize / 2.0f;
    glm::vec2 rectCenter = rectPos + halfExtents;

    glm::vec2 diff = center - rectCenter;
    glm::vec2 clamped = glm::clamp(diff, -halfExtents, halfExtents);
    glm::vec2 closest = rectCenter + clamped;
    diff = closest - center;

    return glm::length(diff) < radius;
}

void Ball::bounceOffPaddle(const Paddle& paddle) {
    // 패들의 어느 위치에 맞았는지에 따라 각도 조정
    float paddleCenter = paddle.position.x + paddle.size.x / 2.0f;
    float ballCenter = position.x + radius;
    float offset = (ballCenter - paddleCenter) / (paddle.size.x / 2.0f); // -1.0 ~ 1.0

    float speed = glm::length(velocity);
    float angle = offset * 60.0f; // 최대 60도 편향
    float rad = glm::radians(angle);

    velocity.x = speed * std::sin(rad);
    velocity.y = -std::abs(velocity.y);

    // 최소 속도 보장
    if (std::abs(velocity.x) < 30.0f)
        velocity.x = (velocity.x >= 0 ? 1 : -1) * 30.0f;
}
