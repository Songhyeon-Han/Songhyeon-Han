#pragma once
#include <glm/glm.hpp>

struct Brick {
    glm::vec2 position;
    glm::vec2 size;
    glm::vec4 color;
    bool destroyed;

    Brick(glm::vec2 pos, glm::vec2 sz, glm::vec4 col)
        : position(pos), size(sz), color(col), destroyed(false) {}
};
