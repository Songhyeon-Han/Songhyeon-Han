#version 330 core
in vec2 TexCoords;
out vec4 color;

uniform vec4 spriteColor;

void main()
{
    // 텍스처 없이 단색으로 렌더링
    color = spriteColor;
}
