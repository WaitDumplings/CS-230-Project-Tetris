#include "Piece.h"
#include <cassert>
#include <iostream>

// class Piece;

Piece::Piece(PieceType t, int r0, int c0, bool live)
    : type(t), r(r0), c(c0), rot(0), live(live) {}

PieceType Piece::getType() const {
    return type;
}

int Piece::getRow() const {
    return r;
}

int Piece::getCol() const {
    return c;
}

int Piece::getRot() const {
    return rot;
}

std::array<CellOffset, 4> Piece::offsets() const {
    switch (type) {
        case PieceType::O:
            // O (square)：2x2，
            return { CellOffset{0,0}, CellOffset{0,1}, CellOffset{1,0}, CellOffset{1,1} };
        
        case PieceType::I:
            // I (line)：4x1 (inital)，
            if (rot % 2 == 0) {
                // line：4x1
                return { CellOffset{0,0}, CellOffset{1,0}, CellOffset{2,0}, CellOffset{3,0} };
            } else {
                // stroke：1x4
                return { CellOffset{1,-1}, CellOffset{1,0}, CellOffset{1,1}, CellOffset{1,2} };
            }

        case PieceType::S:
            // S (zig-zag)：2x3，
            //         - -  x
            //   x x   - -  x x
            // x x     - -    x
            // ((0, 1), (0, 2), (1, 0), (1, 1)) -> ((1, 1), (0, 1), (0, 0), (-1, 0))
            // std::cout << rot<<std::endl;
            if (rot % 2 == 0) {
                // zig-zag：2x3
                return { CellOffset{0,1}, CellOffset{0,2}, CellOffset{1,0}, CellOffset{1,1} };
            } else {
                // reverse zig-zag：3x2 
                return { CellOffset{1,1}, CellOffset{0,1}, CellOffset{0,0}, CellOffset{-1,0} };
            }

        case PieceType::Z:
            // Z (reverse zig-zag)：2x3，
            //         - -    x
            // x x     - -  x x
            //   x x   - -  x
            // ((0, 0), (0, 1), (1, 1), (1, 2)) -> ((1, 0), (0, 0), (0, 1), (-1, 1))
            if (rot % 2 == 0) {
                // reverse Z zig-zag：2x3
               return { CellOffset{0,0}, CellOffset{0,1}, CellOffset{1,1}, CellOffset{1,2} };
            } else {
                // reverse reverse Z zig-zag：3x2 
                return { CellOffset{1,0}, CellOffset{0,0}, CellOffset{0,1}, CellOffset{-1,1} };
            }

        case PieceType::J:
            // J (reverse L)：3x2，
            if (rot % 4 == 0) {
                // reverse L：3x2
                return { CellOffset{0,0}, CellOffset{1,0}, CellOffset{2,0}, CellOffset{2,1} };
            } else if (rot % 4 == 1) {
                // reverse L rotated CW：2x3
                return { CellOffset{0,0}, CellOffset{0,1}, CellOffset{0,2}, CellOffset{1,0} };
            } else if (rot % 4 == 2) {
                // reverse L rotated 180°：3x2
                return { CellOffset{0,0}, CellOffset{0,1}, CellOffset{1,1}, CellOffset{2,1} };
            } else {
                // reverse L rotated CCW：2x3
                return { CellOffset{0,2}, CellOffset{1,0}, CellOffset{1,1}, CellOffset{1,2} };
            }
        case PieceType::L:
            // L (L)：3x2，
            if (rot % 4 == 0) {
                // L：3x2
                return { CellOffset{0,1}, CellOffset{1,1}, CellOffset{2,1}, CellOffset{2,0} };
            } else if (rot % 4 == 1) {
                // L rotated CW：2x3
                return { CellOffset{0,0}, CellOffset{1,0}, CellOffset{1,1}, CellOffset{1,2} };
            } else if (rot % 4 == 2) {
                // L rotated 180°：3x2
                return { CellOffset{0,0}, CellOffset{0,1}, CellOffset{1,0}, CellOffset{2,0} };
            } else {
                // L rotated CCW：2x3
                return { CellOffset{0,0}, CellOffset{0,1}, CellOffset{0,2}, CellOffset{1,2} };
            }
        case PieceType::T:
            // T (T)：2x3，
            if (rot % 4 == 0) {
                // T：2x3
                return { CellOffset{0,0}, CellOffset{0,1}, CellOffset{0,2}, CellOffset{1,1} };
            } else if (rot % 4 == 1) {
                // T rotated CW：3x2
                return { CellOffset{0,1}, CellOffset{1,0}, CellOffset{1,1}, CellOffset{2,1} };
            } else if (rot % 4 == 2) {
                // T rotated 180°：2x3
                return { CellOffset{0,1}, CellOffset{1,0}, CellOffset{1,1}, CellOffset{1,2} };
            } else {
                // T rotated CCW：3x2
                return { CellOffset{0,0}, CellOffset{1,0}, CellOffset{1,1}, CellOffset{2,0} };
            }
        default:
            // TBD
            assert(false && "Unhandled PieceType in offsets()");
            return { CellOffset{0,0}, CellOffset{0,0}, CellOffset{0,0}, CellOffset{0,0} };
    }
}

Piece Piece::moved(int dr, int dc) const {
    Piece p = *this;
    p.r += dr;
    p.c += dc;
    return p;
}

Piece Piece::rotatedCW() const {
    Piece p = *this;
    p.rot = (p.rot + 1) % 4;
    return p;
}