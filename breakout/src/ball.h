#pragma once
#include <glm/glm.hpp>
#include "paddle.h"

struct Ball {
    glm::vec2 position;
    glm::vec2 velocity;
    float radius;
    bool stuck;   // 패들 위에 붙어 있는 상태
    glm::vec4 color;

    Ball(const Paddle& paddle);
    void reset(const Paddle& paddle);
    void update(float dt, float screenWidth, float screenHeight);

    // AABB와 원의 충돌 감지
    bool collidesWith(glm::vec2 rectPos, glm::vec2 rectSize) const;
    // 패들과 충돌 시 반사 각도 계산
    void bounceOffPaddle(const Paddle& paddle);
};
