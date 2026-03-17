#include "Render.h"
#include "Board.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

#include <stdexcept>

static std::string readTextFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Cannot open file: " << path << "\n";
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void Renderer::drawPiece(const Piece& p, const glm::vec4& color) {
    auto offs = p.offsets();

    for (auto& off : offs) {
        int r = p.getRow() + off.dr;
        int c = p.getCol() + off.dc;

        drawCell(r, c, color);
    }
}

static unsigned int compileShader(GLenum type, const char* src) {
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    int ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]; glGetShaderInfoLog(s, 2048, nullptr, log);
        std::cerr << "Shader compile error:\n" << log << "\n";
        glDeleteShader(s);
        return 0;
    }
    return s;
}

static unsigned int linkProgram(unsigned int vs, unsigned int fs) {
    unsigned int p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    int ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]; glGetProgramInfoLog(p, 2048, nullptr, log);
        std::cerr << "Program link error:\n" << log << "\n";
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

bool Renderer::init(int sw, int sh, int boardCols, int boardRows) {
    screenW = sw;
    screenH = sh;
    cols = boardCols;
    rows = boardRows;

    cellSize = 1.0f;
    blockDepth = 0.5f;

    boardOrigin = glm::vec3(0.0f, 0.0f, 0.0f);

    // ---------- load shaders from files ----------
    std::string flatVsCode  = readTextFile("shaders/flat.vert");
    std::string flatFsCode  = readTextFile("shaders/flat.frag");
    std::string phongVsCode = readTextFile("shaders/phong.vert");
    std::string phongFsCode = readTextFile("shaders/phong.frag");

    if (flatVsCode.empty() || flatFsCode.empty()) {
        std::cerr << "Failed to read flat shader files.\n";
        return false;
    }

    if (phongVsCode.empty() || phongFsCode.empty()) {
        std::cerr << "Failed to read phong shader files.\n";
        return false;
    }

    if (!flatShader.loadFromSource(flatVsCode.c_str(), flatFsCode.c_str())) {
        std::cerr << "Failed to create flat shader.\n";
        return false;
    }

    if (!phongShader.loadFromSource(phongVsCode.c_str(), phongFsCode.c_str())) {
        std::cerr << "Failed to create phong shader.\n";
        return false;
    }

    // ---------- unit quad on XY plane ----------
    float verts[] = {
        0.f, 0.f, 0.f,   1.f, 0.f, 0.f,   1.f, 1.f, 0.f,
        0.f, 0.f, 0.f,   1.f, 1.f, 0.f,   0.f, 1.f, 0.f
    };

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0,                  // location = 0
        3,                  // x, y, z
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),  // one vertex = 3 floats
        (void*)0
    );

    updateCamera();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return true;
}

void Renderer::updateCamera() {
    float aspect = (screenH == 0) ? 1.0f
        : static_cast<float>(screenW) / static_cast<float>(screenH);

    // glm::perspective(fovy, aspect, near, far)
    proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);

    float boardW = cols * cellSize;
    float boardH = rows * cellSize;
    // std::cout << boardW << " " << boardH << "\n";
    glm::vec3 target(
        boardOrigin.x + boardW * 0.5f,
        boardOrigin.y + boardH * 0.5f,
        boardOrigin.z + blockDepth * 0.5f
    );

    float maxDim = std::max(boardW, boardH);

    glm::vec3 eye(
        target.x + 0.45f * maxDim + shakeX,
        target.y + 0.25f * maxDim + shakeY,
        target.z + 1.35f * maxDim
    );

    view = glm::lookAt(
        eye,
        target,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    flatShader.use();
    flatShader.setMat4("uProj", proj);
    flatShader.setMat4("uView", view);

    phongShader.use();
    phongShader.setMat4("uProj", proj);
    phongShader.setMat4("uView", view);
}

void Renderer::beginFrame() {
    // set game window at the center of the screen window
    glViewport(0, 0, screenW, screenH);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(vao);
    updateCamera();
}

void Renderer::shutdown() {
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);

    flatShader.destroy();
    phongShader.destroy();

    vbo = 0;
    vao = 0;
}

void Renderer::endFrame() {
    glBindVertexArray(0);
}

void Renderer::drawCell(int r, int c, const glm::vec4& color) {
    int rr = rows - 1 - r;

    float x = boardOrigin.x + c * cellSize;
    float y = boardOrigin.y + rr * cellSize;
    float z = boardOrigin.z;

    float pad = cellSize * 0.08f;
    float s = cellSize - 2.0f * pad;
    float d = blockDepth;

    glm::vec4 topColor   = color;
    glm::vec4 rightColor = glm::vec4(color.r * 0.78f, color.g * 0.78f, color.b * 0.78f, color.a);
    glm::vec4 frontColor = glm::vec4(color.r * 0.62f, color.g * 0.62f, color.b * 0.62f, color.a);

    auto drawFace = [&](const glm::mat4& model, const glm::vec4& faceColor) {
        flatShader.use();
        flatShader.setMat4("uModel", model);
        flatShader.setVec4("uColor", faceColor);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    };

    // 1) front face: XY plane
    {
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(x + pad, y + pad, z));
        model = glm::scale(model, glm::vec3(s, s, 1.0f));
        drawFace(model, topColor);
    }

    // 2) right face: YZ plane
    {
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(x + pad + s, y + pad, z));
        model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(d, s, 1.0f));
        drawFace(model, rightColor);
    }

    // 3) top face: XZ plane
    {
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(x + pad, y + pad, z));
        model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(s, d, 1.0f));
        drawFace(model, frontColor);
    }
}

void Renderer::drawBoard(const Board& board) {
    // Board：0=empty，1=occupied
    for (int r = 0; r < board.getRow(); ++r) {
        for (int c = 0; c < board.getCol(); ++c) {
            int v = board.at(r, c);
            if (v == 0) continue;

            // set color by value
            drawCell(r, c, glm::vec4(0.3f, 0.7f, 0.4f, 1.0f));
        }
    }
}

void Renderer::drawBoardBorder(const glm::vec4& color) {
    float boardW = cols * cellSize;
    float boardH = rows * cellSize;

    float x0 = boardOrigin.x;
    float y0 = boardOrigin.y;
    float z0 = boardOrigin.z - 0.001f; // top

    float t = 0.1f; // boarder thickness

    auto drawRect = [&](float x, float y, float w, float h) {
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(x, y, z0));
        model = glm::scale(model, glm::vec3(w, h, 1.0f));

        flatShader.use();
        flatShader.setMat4("uModel", model);
        flatShader.setVec4("uColor", color);

        glDrawArrays(GL_TRIANGLES, 0, 6);
    };

    // bottom / top / left / right
    drawRect(x0,            y0,             boardW, t);
    drawRect(x0,            y0 + boardH - t, boardW, t);
    drawRect(x0,            y0,             t,      boardH);
    drawRect(x0 + boardW - t, y0,           t,      boardH);
}

void Renderer::setShake(float dx, float dy) {
    shakeX = dx;
    shakeY = dy;
}

void Renderer::drawClearFlash(const std::vector<int>& rows, float alpha) {
    if (rows.empty()) return;

    glm::vec4 col(0.95f, 0.95f, 0.95f, alpha); // flash white

    for (int r : rows) {
        for (int c = 0; c < cols; ++c) {
            drawCell(r, c, col);
        }
    }
}

// ----------- shader part -----------
void Renderer::setLightX01(float x01) {
    if (x01 < 0.0f) x01 = 0.0f;
    if (x01 > 1.0f) x01 = 1.0f;
    lightX01 = x01;
}

void Renderer::setLightIntensity(float s) {
    if (s < 0.0f) s = 0.0f;
    lightIntensity = s;
}

glm::vec3 Renderer::getLightWorldPos() const {
    float boardW = cols * cellSize;
    float boardH = rows * cellSize;

    float x = boardOrigin.x + lightX01 * boardW;
    float y = boardOrigin.y + boardH + 1.0f * cellSize;
    float z = boardOrigin.z + 1.0f * blockDepth + 1.0f * cellSize;

    return glm::vec3(x, y, z);
}

glm::vec3 Renderer::getCameraWorldPos() const {
    float boardW = cols * cellSize;
    float boardH = rows * cellSize;

    glm::vec3 target(
        boardOrigin.x + boardW * 0.5f,
        boardOrigin.y + boardH * 0.5f,
        boardOrigin.z + blockDepth * 0.5f
    );

    float maxDim = std::max(boardW, boardH);

    glm::vec3 eye(
        target.x + 0.55f * maxDim + shakeX,
        target.y + 0.35f * maxDim + shakeY,
        target.z + 1.85f * maxDim
    );

    return eye;
}

void Renderer::drawPiecePhong(const Piece& p, const glm::vec4& color) {
    auto offs = p.offsets();

    // phong for each triangle of that piece
    for (auto& off : offs) {
        int r = p.getRow() + off.dr;
        int c = p.getCol() + off.dc;
        // std::cout << "Drawing cell at (" << r << ", " << c << ")\n";
        drawCellPhong(r, c, color);
    }
    // throw std::runtime_error("debug: pos for piece check");
    // (0,4), (0,5), (0.6), (1, 5): T
}

void Renderer::drawCellPhong(int r, int c, const glm::vec4& color) {

    // OpenGL starts zero from left bottom.
    int rr = rows - 1 - r;

    // grid pos -> world pos (x, y, z)
    float x = boardOrigin.x + c * cellSize;
    float y = boardOrigin.y + rr * cellSize;
    float z = boardOrigin.z;

    float pad = cellSize * 0.05f;
    float s = cellSize - 2.0f * pad;
    float d = blockDepth;

    glm::vec3 lightPos = getLightWorldPos();
    glm::vec3 viewPos  = getCameraWorldPos();

    auto drawFace = [&](const glm::mat4& model, const glm::vec3& normal) {
        phongShader.use();
        phongShader.setMat4("uModel", model);
        phongShader.setVec4("uColor", color);
        phongShader.setVec3("uNormal", normal);
        phongShader.setVec3("uLightPos", lightPos);
        phongShader.setVec3("uViewPos", viewPos);
        phongShader.setFloat("uLightIntensity", lightIntensity);
        phongShader.setFloat("uAmbientStrength", 0.25f);
        phongShader.setFloat("uSpecularStrength", 0.70f);
        phongShader.setFloat("uShininess", 24.0f);

        glDrawArrays(GL_TRIANGLES, 0, 6);
    };

    glm::vec3 normal_xy(0.0f, 0.0f, 1.0f);
    glm::vec3 normal_yz(1.0f, 0.0f, 0.0f);
    glm::vec3 normal_xz(0.0f, 1.0f, 0.0f);

    // 1) front face: XY plane
    glm::mat4 model_xy(1.0f);
    // s = cellSize - 2.0f * pad;
    // (0, 0) -> (0, 0) -> (x + pad, y + pad)
    // (1, 1) -> (s, s) -> (x + pad + s, y + pad + s)
    // model = I * T * S -> I * T * S * vert
    model_xy = glm::translate(model_xy, glm::vec3(x + pad, y + pad, z));
    model_xy = glm::scale(model_xy, glm::vec3(s, s, 1.0f));
    drawFace(model_xy, normal_xy);

    // 2) right face: YZ plane
    glm::mat4 model_yz(1.0f);
    model_yz = glm::translate(model_yz, glm::vec3(x + pad + s, y + pad, z));
    model_yz = glm::rotate(model_yz, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    model_yz = glm::scale(model_yz, glm::vec3(d, s, 1.0f));
    drawFace(model_yz, normal_yz);

    // 3) top face: XZ plane
    glm::mat4 model_xz(1.0f);
    model_xz = glm::translate(model_xz, glm::vec3(x + pad, y + pad, z));
    model_xz = glm::rotate(model_xz, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    model_xz = glm::scale(model_xz, glm::vec3(s, d, 1.0f));
    drawFace(model_xz, normal_xz);
}

void Renderer::drawLightMarker() {
    glm::vec3 lp = getLightWorldPos();

    float s = 0.5f * cellSize;

    glm::mat4 model(1.0f);
    model = glm::translate(model, glm::vec3(lp.x - 0.5f * s, lp.y - 0.5f * s, lp.z - 3.0f));
    model = glm::scale(model, glm::vec3(s, s, 1.0f));

    flatShader.use();
    flatShader.setMat4("uModel", model);
    flatShader.setVec4("uColor", glm::vec4(1.0f, 1.0f, 0.5f, 1.0f));

    glDrawArrays(GL_TRIANGLES, 0, 6);
}