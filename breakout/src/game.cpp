#include "game.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

Game::Game(unsigned int w, unsigned int h)
    : state(GameState::ACTIVE), width(w), height(h),
      lives(3), score(0), renderer(nullptr), paddle(nullptr), ball(nullptr) {}

Game::~Game() {
    delete renderer;
    delete paddle;
    delete ball;
}

void Game::init() {
    spriteShader.load("shaders/sprite.vert", "shaders/sprite.frag");

    // 직교 투영 행렬 설정 (2D 렌더링)
    glm::mat4 projection = glm::ortho(0.0f, (float)width, (float)height, 0.0f, -1.0f, 1.0f);
    spriteShader.use();
    spriteShader.setMat4("projection", projection);

    renderer = new SpriteRenderer(spriteShader);
    paddle = new Paddle((float)width, (float)height);
    ball = new Ball(*paddle);
    level.init(width, height);
}

void Game::processInput(GLFWwindow* window, float dt) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (state == GameState::ACTIVE) {
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            paddle->moveLeft(dt);
            if (ball->stuck)
                ball->position.x = paddle->position.x + paddle->size.x / 2.0f - ball->radius;
        }
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            paddle->moveRight(dt, (float)width);
            if (ball->stuck)
                ball->position.x = paddle->position.x + paddle->size.x / 2.0f - ball->radius;
        }
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
            ball->stuck = false;
    }

    // R키로 재시작
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        state = GameState::ACTIVE;
        lives = 3;
        score = 0;
        paddle->reset((float)width, (float)height);
        ball->reset(*paddle);
        level.init(width, height);
    }
}

void Game::update(float dt) {
    if (state != GameState::ACTIVE) return;

    ball->update(dt, (float)width, (float)height);
    checkCollisions();

    // 공이 바닥 아래로 떨어짐
    if (ball->position.y > (float)height) {
        lives--;
        std::cout << "생명 남음: " << lives << "\n";
        if (lives <= 0) {
            state = GameState::LOSE;
            std::cout << "게임 오버! 최종 점수: " << score << "\n";
        } else {
            resetBall();
        }
    }

    if (level.isComplete()) {
        state = GameState::WIN;
        std::cout << "승리! 최종 점수: " << score << "\n";
    }
}

void Game::checkCollisions() {
    // 벽돌 충돌
    for (auto& brick : level.bricks) {
        if (brick.destroyed) continue;

        if (ball->collidesWith(brick.position, brick.size)) {
            brick.destroyed = true;
            score += 10;

            // 공의 어느 면에서 충돌했는지 판단해 반사
            glm::vec2 bCenter = brick.position + brick.size / 2.0f;
            glm::vec2 ballCenter = ball->position + glm::vec2(ball->radius);
            glm::vec2 diff = ballCenter - bCenter;

            if (std::abs(diff.x) > std::abs(diff.y))
                ball->velocity.x = -ball->velocity.x;
            else
                ball->velocity.y = -ball->velocity.y;

            break; // 한 프레임에 하나의 벽돌만 처리
        }
    }

    // 패들 충돌
    if (!ball->stuck && ball->collidesWith(paddle->position, paddle->size)) {
        if (ball->position.y + ball->radius * 2.0f > paddle->position.y) {
            ball->bounceOffPaddle(*paddle);
        }
    }
}

void Game::resetBall() {
    ball->reset(*paddle);
}

void Game::render() {
    // 배경
    renderer->drawSprite(glm::vec2(0.0f, 0.0f), glm::vec2((float)width, (float)height),
                         glm::vec4(0.05f, 0.05f, 0.1f, 1.0f));

    // 벽돌
    for (const auto& brick : level.bricks) {
        if (!brick.destroyed)
            renderer->drawSprite(brick.position, brick.size, brick.color);
    }

    // 패들
    renderer->drawSprite(paddle->position, paddle->size, paddle->color);

    // 공
    renderer->drawSprite(ball->position, glm::vec2(ball->radius * 2.0f), ball->color);

    // 생명 표시 (작은 사각형)
    for (int i = 0; i < lives; i++) {
        renderer->drawSprite(
            glm::vec2(10.0f + i * 25.0f, (float)height - 25.0f),
            glm::vec2(20.0f, 15.0f),
            glm::vec4(1.0f, 0.3f, 0.3f, 1.0f)
        );
    }

    // WIN/LOSE 오버레이
    if (state == GameState::WIN) {
        renderer->drawSprite(
            glm::vec2((float)width / 2.0f - 100.0f, (float)height / 2.0f - 20.0f),
            glm::vec2(200.0f, 40.0f),
            glm::vec4(0.2f, 1.0f, 0.2f, 0.8f)
        );
    } else if (state == GameState::LOSE) {
        renderer->drawSprite(
            glm::vec2((float)width / 2.0f - 100.0f, (float)height / 2.0f - 20.0f),
            glm::vec2(200.0f, 40.0f),
            glm::vec4(1.0f, 0.2f, 0.2f, 0.8f)
        );
    }
}
