#pragma once
#include <glm/glm.hpp>
#include "shader.h"

class SpriteRenderer {
public:
    SpriteRenderer(Shader& shader);
    ~SpriteRenderer();

    void drawSprite(glm::vec2 position, glm::vec2 size, glm::vec4 color = glm::vec4(1.0f));

private:
    Shader& shader;
    unsigned int quadVAO;

    void initRenderData();
};
