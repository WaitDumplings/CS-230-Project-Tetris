#include "Board.h"
#include "Piece.h"
#include <iostream>
#include <cassert>

Board::Board(int w, int h)
    : col(w), row(h), grid(h, std::vector<int>(w, 0)) {}

int Board::getCol() const {
    return col;
}

int Board::getRow() const {
    return row;
}

int Board::at(int r, int c) const {
    assert(inBounds(r, c));
    return grid[r][c];
}

void Board::set(int r, int c, int value) {
    assert(inBounds(r, c));
    grid[r][c] = value;
}

bool Board::inBounds(int r, int c) const {
    return r >= 0 && r < row && c >= 0 && c < col;
}

void Board::printBoard() const {
    for (const auto& line : grid) {
        for (const auto& cell : line) {
            std::cout << cell << " ";
        }
        std::cout << std::endl;
    }
}   

bool Board::canPlace(const Piece& piece) const {
    for (const auto& off : piece.offsets()) {
        int rr = piece.getRow() + off.dr;
        int cc = piece.getCol() + off.dc;
        if (!inBounds(rr, cc)) return false;
        if (at(rr, cc) != 0) return false;
    }
    return true;
}

void Board::lockPiece(const Piece& piece, int id) {
    for (const auto& off : piece.offsets()) {
        int rr = piece.getRow() + off.dr;
        int cc = piece.getCol() + off.dc;
        set(rr, cc, id);
    }
}