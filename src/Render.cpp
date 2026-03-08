#include "Render.h"
#include "Board.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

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
    screenW = sw; screenH = sh;
    cols = boardCols; rows = boardRows;

    // set the screen origin
    cellSize = std::min((float)screenW / cols, (float)screenH / rows);

    const char* vsSrc = R"GLSL(
        #version 330 core
        layout(location=0) in vec2 aPos;   // unit quad [0,1]
        uniform mat4 uProj;
        uniform mat4 uModel;
        void main() {
            gl_Position = uProj * uModel * vec4(aPos, 0.0, 1.0);
        }
    )GLSL";

    const char* fsSrc = R"GLSL(
        #version 330 core
        out vec4 FragColor;
        uniform vec4 uColor;
        void main() {
            FragColor = uColor;
        }
    )GLSL";

    unsigned int vs = compileShader(GL_VERTEX_SHADER, vsSrc);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fsSrc);
    if (!vs || !fs) return false;

    prog = linkProgram(vs, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);
    if (!prog) return false;

    uProj  = glGetUniformLocation(prog, "uProj");
    uModel = glGetUniformLocation(prog, "uModel");
    uColor = glGetUniformLocation(prog, "uColor");

    // unit quad: (0,0) (1,0) (1,1) (0,1) 用两个三角形
    float verts[] = {
        0.f, 0.f,  1.f, 0.f,  1.f, 1.f,
        0.f, 0.f,  1.f, 1.f,  0.f, 1.f
    };

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glBindVertexArray(0);

    glUseProgram(prog);

    // set ortho projection
    glm::mat4 proj = glm::ortho(0.0f, (float)screenW, 0.0f, (float)screenH);
    setOrtho(proj);

    // 2D
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    return true;
}

void Renderer::shutdown() {
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (prog) glDeleteProgram(prog);
    vbo = vao = prog = 0;
}

void Renderer::beginFrame() {
    glViewport(0, 0, screenW, screenH);
    glClearColor(0.06f, 0.06f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // 每帧强制开启 blending
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(prog);
    glBindVertexArray(vao);

    // DEBUG For BLENDING
    // static bool once = true;
    // if (once) {
    //     once = false;

    //     std::cerr << "GL_BLEND enabled: " << glIsEnabled(GL_BLEND) << "\n";

    //     GLint srcRGB=0, dstRGB=0, srcA=0, dstA=0;
    //     glGetIntegerv(GL_BLEND_SRC_RGB, &srcRGB);
    //     glGetIntegerv(GL_BLEND_DST_RGB, &dstRGB);
    //     glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcA);
    //     glGetIntegerv(GL_BLEND_DST_ALPHA, &dstA);
    //     std::cerr << "BlendFunc RGB: " << srcRGB << " , " << dstRGB << "\n";
    //     std::cerr << "BlendFunc  A : " << srcA   << " , " << dstA   << "\n";

    //     GLboolean mask[4];
    //     glGetBooleanv(GL_COLOR_WRITEMASK, mask);
    //     std::cerr << "ColorMask RGBA: "
    //             << mask[0] << mask[1] << mask[2] << mask[3] << "\n";

    //     std::cerr << "SCISSOR: " << glIsEnabled(GL_SCISSOR_TEST)
    //             << "  DEPTH: " << glIsEnabled(GL_DEPTH_TEST) << "\n";

    //     std::cerr << "GL error after beginFrame: " << glGetError() << "\n";
    // }   
}

void Renderer::endFrame() {
    glBindVertexArray(0);
}

void Renderer::setOrtho(const glm::mat4& projMat) {
    glUseProgram(prog);
    glUniformMatrix4fv(uProj, 1, GL_FALSE, &projMat[0][0]);
}

// r,c：board axis
void Renderer::drawCell(int r, int c, const glm::vec4& color) {
    int rr = (rows - 1 - r);

    // float x = c * cellSize;
    // float y = rr * cellSize;

    float x = originX + shakeX + c * cellSize;
    float y = originY + shakeY + rr * cellSize;
    float pad = cellSize * 0.06f;
    float s = cellSize - 2.0f * pad;

    glm::mat4 model(1.0f);
    model = glm::translate(model, glm::vec3(x + pad, y + pad, 0.0f));
    model = glm::scale(model, glm::vec3(s, s, 1.0f));

    glUniformMatrix4fv(uModel, 1, GL_FALSE, &model[0][0]);
    glUniform4fv(uColor, 1, &color[0]);

    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void Renderer::drawBoard(const Board& board) {
    // Board：0=empty，1=occupied
    for (int r = 0; r < board.getRow(); ++r) {
        for (int c = 0; c < board.getCol(); ++c) {
            int v = board.at(r, c);
            if (v == 0) continue;

            // set color by value
            drawCell(r, c, glm::vec4(0.2f, 0.8f, 0.4f, 1.0f));
        }
    }
}

void Renderer::drawBoardBorder(const glm::vec4& color) {
    float boardW = cols * cellSize;
    float boardH = rows * cellSize;
    // float x0 = originX;
    // float y0 = originY;

    float x0 = originX + shakeX;
    float y0 = originY + shakeY;

    float t = std::max(2.0f, cellSize * 0.06f); // thickness of the boarder

    auto drawRect = [&](float x, float y, float w, float h) {
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(x, y, 0.0f));
        model = glm::scale(model, glm::vec3(w, h, 1.0f));
        glUniformMatrix4fv(uModel, 1, GL_FALSE, &model[0][0]);
        glUniform4fv(uColor, 1, &color[0]);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    };

    // bottom / top / left / right
    drawRect(x0,         y0,          boardW, t);
    drawRect(x0,         y0+boardH-t,  boardW, t);
    drawRect(x0,         y0,          t,      boardH);
    drawRect(x0+boardW-t,y0,          t,      boardH);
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
