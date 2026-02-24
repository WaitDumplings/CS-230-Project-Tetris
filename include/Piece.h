#pragma once
#include <array>

enum class PieceType {
    O
    // 以后加: I, T, S, Z, J, L
};

struct CellOffset {
    int dr;
    int dc;
};

class Piece {
private:
    PieceType type;
    int r;     // anchor row on board
    int c;     // anchor col on board
    int rot;   // 0..3
    bool live; // 

public:
    Piece(PieceType t, int r0, int c0, bool live = true);

    PieceType getType() const;
    int getRow() const;   // anchor row
    int getCol() const;   // anchor col
    int getRot() const;

    std::array<CellOffset, 4> offsets() const;

    Piece moved(int dr, int dc) const;
    Piece rotatedCW() const;   // 先给 O 用“无变化”实现也行
};