#include "game_level.h"

void GameLevel::init(unsigned int screenWidth, unsigned int screenHeight) {
    bricks.clear();

    const int COLS = 14;
    const int ROWS = 6;
    float brickW = (float)screenWidth / COLS;
    float brickH = 28.0f;
    float padding = 2.0f;

    // 행마다 다른 색상
    glm::vec4 rowColors[ROWS] = {
        {1.0f, 0.3f, 0.3f, 1.0f}, // 빨강
        {1.0f, 0.6f, 0.2f, 1.0f}, // 주황
        {1.0f, 0.9f, 0.2f, 1.0f}, // 노랑
        {0.3f, 0.9f, 0.3f, 1.0f}, // 초록
        {0.3f, 0.6f, 1.0f, 1.0f}, // 파랑
        {0.7f, 0.3f, 1.0f, 1.0f}, // 보라
    };

    float startY = 60.0f;

    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            float x = col * brickW + padding;
            float y = startY + row * (brickH + padding);
            glm::vec2 pos(x, y);
            glm::vec2 size(brickW - padding * 2, brickH);
            bricks.emplace_back(pos, size, rowColors[row]);
        }
    }
}

bool GameLevel::isComplete() const {
    for (const auto& b : bricks)
        if (!b.destroyed) return false;
    return true;
}
