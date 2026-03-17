#pragma once

#include <vector>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include "Piece.h"
#include "Shader.h"

class Board;

class Renderer {
public:
    bool init(int screenW, int screenH, int boardCols, int boardRows);
    void shutdown();

    void beginFrame();
    void endFrame();

    void updateCamera();

    // basic 2.5D drawing
    void drawCell(int r, int c, const glm::vec4& color);
    void drawBoard(const Board& board);
    void drawBoardBorder(const glm::vec4& color);
    void drawPiece(const Piece& piece, const glm::vec4& color);
    void drawClearFlash(const std::vector<int>& rows, float alpha);

    // phong drawing for falling piece
    void drawPiecePhong(const Piece& piece, const glm::vec4& color);

    // effects / controls
    void setShake(float dx, float dy);
    void setLightX01(float x01);
    void setLightIntensity(float s);
    void drawLightMarker();

private:
    void drawCellPhong(int r, int c, const glm::vec4& color);
    glm::vec3 getLightWorldPos() const;
    glm::vec3 getCameraWorldPos() const;

private:
    Shader flatShader;
    Shader phongShader;

    unsigned int vao = 0;
    unsigned int vbo = 0;

    int screenW = 0;
    int screenH = 0;
    int cols = 0;
    int rows = 0;

    float cellSize = 1.0f;     // world-space size of one cell
    float blockDepth = 0.45f;  // thickness of one block

    glm::vec3 boardOrigin = glm::vec3(0.0f);
    glm::mat4 proj = glm::mat4(1.0f);
    glm::mat4 view = glm::mat4(1.0f);

    float shakeX = 0.0f;
    float shakeY = 0.0f;

    // lighting control
    float lightX01 = 0.5f;       // [0,1], 0=left, 1=right
    float lightIntensity = 1.0f; // brightness scale
};