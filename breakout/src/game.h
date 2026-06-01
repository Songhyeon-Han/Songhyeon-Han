#pragma once
#include <GLFW/glfw3.h>
#include "shader.h"
#include "sprite_renderer.h"
#include "paddle.h"
#include "ball.h"
#include "game_level.h"

enum class GameState { ACTIVE, WIN, LOSE };

class Game {
public:
    GameState state;
    unsigned int width, height;
    int lives;
    int score;

    Game(unsigned int width, unsigned int height);
    ~Game();

    void init();
    void processInput(GLFWwindow* window, float dt);
    void update(float dt);
    void render();

private:
    Shader spriteShader;
    SpriteRenderer* renderer;
    Paddle* paddle;
    Ball* ball;
    GameLevel level;

    void checkCollisions();
    void resetBall();
};
