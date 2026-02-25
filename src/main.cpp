#include <iostream>
#include <string>
#include "Board.h"
#include "Piece.h"
#include <random>

PieceType test = PieceType::T;

static std::mt19937 rng{ std::random_device{}() };

static bool tick(Board& board, Piece& cur) {
    Piece down = cur.moved(1, 0);
    if (board.canPlace(down)) {
        cur = down;
        return true; // Falling
    }

    // lock
    board.lockPiece(cur, 1);

    // generate a new piece
    // Block Categories: O, I, S, Z, J, L, T
    std::array<PieceType, 7> blockNames = {
        PieceType::O, PieceType::I, PieceType::S,
        PieceType::Z, PieceType::J, PieceType::L, PieceType::T
    };

    // get a random number [0, 7)
    std::uniform_int_distribution<int> dist(0, static_cast<int>(blockNames.size()) - 1);
    int idx = dist(rng);
    // cur = Piece(blockNames[idx], 0, 4, true);

    cur = Piece(test, 0, board.getCol() / 2 - 1, true); // FOR DEBUG

    // Game Over
    return board.canPlace(cur);
}

// '@' : falling piecel: '#' : locked piece; '.' : empty
static void printWithPiece(const Board& board, const Piece& piece) {
    for (int r = 0; r < board.getRow(); ++r) {
        for (int c = 0; c < board.getCol(); ++c) {
            char ch = (board.at(r, c) == 0) ? '.' : '#';

            // show '@' to represent block
            for (const auto& off : piece.offsets()) {
                int rr = piece.getRow() + off.dr;
                int cc = piece.getCol() + off.dc;
                if (rr == r && cc == c) {
                    ch = '@';
                    break;
                }
            }

            std::cout << ch << ' ';
        }
        std::cout << '\n';
    }
}


int main() {
    // Set Board: 10 x 20
    int boardWidth = 10;
    int boardHeight = 20;

    Board board(boardWidth, boardHeight);

    // Initial Piece: O, at top-middle of board
    // Piece cur(PieceType::O, 0, boardWidth / 2 - 1);
    Piece cur(test, 0, boardWidth / 2 - 1); // FOR DEBUG

    std::cout << "Controls: a=left, d=right, s=down, w=rotate, q=quit\n";

    while (true) {
        printWithPiece(board, cur);
        std::cout << "> ";

        std::string line;
        if (!std::getline(std::cin, line)) break;

        // empty = 's'
        if (line.empty()) {
            if (!tick(board, cur)) {
                std::cout << "Game Over!\n";
                break;
            }
            std::cout << "\n";
            continue;
        }

        char cmd = line[0];
        if (cmd == 'q') break;

        // s：down
        if (cmd == 's') {
            if (!tick(board, cur)) {
                std::cout << "Game Over!\n";
                break;
            }
            std::cout << "\n";
            continue;
        }

        // asd: mv; w: rotate
        Piece next = cur;
        if (cmd == 'a') next = cur.moved(0, -1);
        else if (cmd == 'd') next = cur.moved(0,  1);
        else if (cmd == 'w') next = cur.rotatedCW();

        if (board.canPlace(next)) {
            cur = next;
        }

        std::cout << "\n";
    }

    return 0;
}