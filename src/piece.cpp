#include "Piece.h"
#include <cassert>

class Piece;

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
    // Rotate clockwise: rot 0->1->2->3->0
    p.rot = (p.rot + 1) % 4;
    return p;
}