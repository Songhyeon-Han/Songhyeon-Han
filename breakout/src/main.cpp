#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "game.h"

const unsigned int SCR_WIDTH  = 800;
const unsigned int SCR_HEIGHT = 600;

Game* breakoutGame = nullptr;

void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

int main() {
    // GLFW 초기화
    if (!glfwInit()) {
        std::cerr << "GLFW 초기화 실패\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Breakout - OpenGL", nullptr, nullptr);
    if (!window) {
        std::cerr << "창 생성 실패\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // GLAD 로드 (OpenGL 함수 포인터 초기화)
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD 초기화 실패\n";
        return -1;
    }

    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    breakoutGame = new Game(SCR_WIDTH, SCR_HEIGHT);
    breakoutGame->init();

    std::cout << "=== Breakout 게임 ===\n";
    std::cout << "조작: 방향키(←→) 또는 A/D - 패들 이동\n";
    std::cout << "      Space - 공 발사\n";
    std::cout << "      R     - 재시작\n";
    std::cout << "      ESC   - 종료\n";

    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        float dt = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // 60fps 제한
        if (dt > 0.05f) dt = 0.05f;

        breakoutGame->processInput(window, dt);
        breakoutGame->update(dt);

        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        breakoutGame->render();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    delete breakoutGame;
    glfwTerminate();
    return 0;
}
