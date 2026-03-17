#pragma once
#include <array>

// Block types and names
enum class PieceType {
    O,
    I,
    S,
    Z,
    J,
    L,
    T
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
    Piece rotatedCW() const;  
};