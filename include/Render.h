#pragma once
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include "Piece.h"

class Board;

class Renderer {
public:
    bool init(int screenW, int screenH, int boardCols, int boardRows);
    void shutdown();

    void beginFrame();
    void endFrame();

    void setOrtho(const glm::mat4& proj);
    void drawCell(int r, int c, const glm::vec4& color);     // 画一个格子
    void drawBoard(const Board& board);
    void drawBoardBorder(const glm::vec4& color);
    void drawPiece(const Piece& piece, const glm::vec4& color);
    void setShake(float dx, float dy);
    void drawClearFlash(const std::vector<int>& rows, float alpha);

private:
    unsigned int prog = 0;
    unsigned int vao = 0;
    unsigned int vbo = 0;

    int uProj = -1;
    int uModel = -1;
    int uColor = -1;

    int screenW = 0, screenH = 0;
    int cols = 0, rows = 0;
    float cellSize = 24.0f;  // 像素大小（你可改）

    float originX = 0.0f;
    float originY = 0.0f;

    float shakeX = 0.0f;
    float shakeY = 0.0f;

};