#pragma once
#include <vector>

class Board {
private:
    int col;
    int row;
    std::vector<std::vector<int>> grid; // gird[row][col]

public:
    Board(int w, int h);
    
    int getCol() const;
    int getRow() const;
    int at(int r, int c) const;
    void set(int r, int c, int value);
    bool inBounds(int r, int c) const;

    // For Debug
    void printBoard() const;
};