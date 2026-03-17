#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include "Game.h"
#include "Render.h"

// light control params
#define LIGHT_POS 0.5f
#define LIGHT_INTENSITY 3.0f

// canvas size: 600x900
#define screenW 600
#define screenH 900

#define GRAY_COLOR glm::vec4(0.85f, 0.85f, 0.95f, 1.0f)
#define GRAY_COLOR_A glm::vec4(0.85f, 0.85f, 0.95f, 0.3f)
#define CYAN_COLOR glm::vec4(0.2f, 0.6f, 0.95f, 1.0f)

static Piece computeGhost(const Board& board, const Piece& cur) {
    Piece g = cur;
    while (board.canPlace(g.moved(1, 0))) {
        g = g.moved(1, 0);
    }
    return g;
}

int main() {

    // Prepare for the context and renderer
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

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
    cfg.gravityBase = 0.8;
    cfg.lockDelay = 0.5;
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

    float lightX = LIGHT_POS;
    renderer.setLightX01(lightX);
    renderer.setLightIntensity(LIGHT_INTENSITY);

    // ===== Edge-trigger input states =====
    auto isDown = [&](int key){ return glfwGetKey(win, key) == GLFW_PRESS; };
    bool prevA=false, prevD=false, prevS=false, prevW=false, prevSpace=false;
    bool prevQ=false, prevE=false;

    double last = glfwGetTime();

    double shakeT = 0.0; // shake timer
    
    while (!glfwWindowShouldClose(win) && !game.isGameOver()) {
        glfwPollEvents();

        // dt
        double now = glfwGetTime();
        double dt = now - last;
        // std::cout << "dt: " << dt << "s\n";
        // AVG: 0.01s (100 FPS)

        last = now;

        // ESC quit
        if (isDown(GLFW_KEY_ESCAPE)) break;

        // edge-trigger enqueue (same mapping as your terminal version)
        bool w = isDown(GLFW_KEY_W);
        if (w && !prevW) game.enqueue(Game::Action::RotateCW);
        prevW = w;

        bool a = isDown(GLFW_KEY_A);
        if (a && !prevA) game.enqueue(Game::Action::Left);
        prevA = a;

        bool s = isDown(GLFW_KEY_S);
        if (s && !prevS) game.enqueue(Game::Action::SoftDrop);
        prevS = s;
        
        bool d = isDown(GLFW_KEY_D);
        if (d && !prevD) game.enqueue(Game::Action::Right);
        prevD = d;

        bool space = isDown(GLFW_KEY_SPACE);
        if (space && !prevSpace) {
            game.enqueue(Game::Action::HardDrop);
            shakeT = 0.12;
        }
        prevSpace = space;

        bool q = isDown(GLFW_KEY_Q);
        if (q && !prevQ) {
            lightX -= 0.05f;
            if (lightX < 0.0f) lightX = 0.0f;
            renderer.setLightX01(lightX);
        }
        prevQ = q;

        bool e = isDown(GLFW_KEY_E);
        if (e && !prevE) {
            lightX += 0.05f;
            if (lightX > 1.0f) lightX = 1.0f;
            renderer.setLightX01(lightX);
        }
        prevE = e;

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
            // shake 
            dx = float((rand() % 3) - 1) * 2.0f;
            dy = float((rand() % 3) - 1) * 2.0f;
        }
        renderer.setShake(dx, dy);

        // render
        renderer.beginFrame();
        renderer.drawBoardBorder(GRAY_COLOR);
        renderer.drawBoard(game.board());
        renderer.drawLightMarker();

        // flash white
        if (game.clearFxT > 0.0) {
            // std::cout<< game.clearFxT << "\n";
            // alpha linear decay with dt.
            float a = 0.9f * float(game.clearFxT / 0.3);
            renderer.drawClearFlash(game.clearFxRows,  a);
        }

        Piece ghost = computeGhost(game.board(), game.current());
        renderer.drawPiecePhong(game.current(), CYAN_COLOR);
        renderer.drawPiece(ghost, GRAY_COLOR_A);

        renderer.endFrame();
        glfwSwapBuffers(win);

    }

    renderer.shutdown();
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}