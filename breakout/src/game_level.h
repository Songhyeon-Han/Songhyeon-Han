#pragma once
#include <vector>
#include "brick.h"

class GameLevel {
public:
    std::vector<Brick> bricks;

    void init(unsigned int screenWidth, unsigned int screenHeight);
    bool isComplete() const;
};
