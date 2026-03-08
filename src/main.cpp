#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include "Game.h"
#include "Render.h"

static Piece computeGhost(const Board& board, const Piece& cur) {
    Piece g = cur;
    while (board.canPlace(g.moved(1, 0))) {
        g = g.moved(1, 0);
    }
    return g;
}

static void glfwErrorCallback(int code, const char* desc) {
    std::cerr << "GLFW Error " << code << ": " << desc << "\n";
}

int main() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) return 1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    const int screenW = 800, screenH = 900;
    GLFWwindow* win = glfwCreateWindow(screenW, screenH, "TetrisGL", nullptr, nullptr);
    if (!win) { glfwTerminate(); return 1; }

    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load GLAD\n";
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    // ===== Game config (from your non-gl main) =====
    Game::Config cfg;
    cfg.boardW = 10;
    cfg.boardH = 20;
    cfg.gravityBase = 0.5;
    cfg.lockDelay = 0.45;
    cfg.maxActionsPerUpdate = 8;

    Game game(cfg);

    // ===== Renderer =====
    Renderer renderer;
    if (!renderer.init(screenW, screenH, cfg.boardW, cfg.boardH)) {
        std::cerr << "Renderer init failed\n";
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    // ===== Edge-trigger input states =====
    auto isDown = [&](int key){ return glfwGetKey(win, key) == GLFW_PRESS; };
    bool prevA=false, prevD=false, prevS=false, prevW=false, prevSpace=false;

    double last = glfwGetTime();

    double shakeT = 0.0; // 震动计时器
    
    while (!glfwWindowShouldClose(win) && !game.isGameOver()) {
        glfwPollEvents();

        // dt
        double now = glfwGetTime();
        double dt = now - last;
        last = now;

        // ESC quit
        if (isDown(GLFW_KEY_ESCAPE)) break;

        // edge-trigger enqueue (same mapping as your terminal version)
        bool a = isDown(GLFW_KEY_A);
        if (a && !prevA) game.enqueue(Game::Action::Left);
        prevA = a;

        bool d = isDown(GLFW_KEY_D);
        if (d && !prevD) game.enqueue(Game::Action::Right);
        prevD = d;

        bool s = isDown(GLFW_KEY_S);
        if (s && !prevS) game.enqueue(Game::Action::SoftDrop);
        prevS = s;

        bool w = isDown(GLFW_KEY_W);
        if (w && !prevW) game.enqueue(Game::Action::RotateCW);
        prevW = w;

        bool space = isDown(GLFW_KEY_SPACE);
        if (space && !prevSpace) {
            game.enqueue(Game::Action::HardDrop);
            shakeT = 0.12; // 先用 hard drop 当作锁定触发测试
        }
        prevSpace = space;

        // update
        game.update(dt);

        if (game.clearFxT > 0.0) {
            game.clearFxT -= dt;
            if (game.clearFxT <= 0.0) {
                game.clearFxT = 0.0;
                game.clearFxRows.clear();
            }
        }

        float dx = 0.0f, dy = 0.0f;
        if (shakeT > 0.0) {
            shakeT -= dt;
            // 像素级抖动：-2,0,2
            dx = float((rand() % 3) - 1) * 2.0f;
            dy = float((rand() % 3) - 1) * 2.0f;
        }
        renderer.setShake(dx, dy);

        // render
        renderer.beginFrame();
        renderer.drawBoardBorder(glm::vec4(0.9f,0.9f,0.95f,1.0f));
        renderer.drawBoard(game.board());

        // 闪白覆盖（alpha 随时间衰减更好看）
        if (game.clearFxT > 0.0) {
            float a = 0.85f * float(game.clearFxT / 0.15); // 线性衰减
            renderer.drawClearFlash(game.clearFxRows, a);
        }

        Piece ghost = computeGhost(game.board(), game.current());
        renderer.drawPiece(ghost, glm::vec4(0.85f, 0.85f, 0.95f, 0.30f));   // ghost：灰白半透明

        renderer.drawPiece(game.current(), glm::vec4(0.2f, 0.6f, 0.95f, 1.0f)); // 当前块：实心
        renderer.endFrame();
        glfwSwapBuffers(win);

    }

    renderer.shutdown();
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}