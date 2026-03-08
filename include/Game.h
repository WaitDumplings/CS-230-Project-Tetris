#pragma once
#include <deque>
#include <vector>
#include <random>
#include "Board.h"
#include "Piece.h"

class Game {
public:
    enum class Action {
        Left,
        Right,
        SoftDrop,   // Move down by one cell manually (does not lock immediately)
        RotateCW,
        HardDrop    // Drop instantly to the bottom and lock
    };

    struct Config {
        int boardW = 10;
        int boardH = 20;

        // Gravity drop interval (seconds); higher levels fall faster
        double gravityBase = 0.5;      // Interval at level 1
        double gravityMin  = 0.08;     // Minimum interval limit

        // Lock delay after touching the ground (seconds)
        double lockDelay = 0.45;

        // Maximum number of input actions processed per frame
        // (prevents too many actions from being consumed in one update)
        int maxActionsPerUpdate = 8;

        // Minimum number of pieces to keep in the next queue
        // (used for rendering the next preview)
        int nextReserve = 14;
    };

public:
    Game();                         // Default configuration
    explicit Game(const Config& cfg);

    // External systems (keyboard callback / GUI) push actions into the queue
    void enqueue(Action a);

    // Called every frame: dt is the elapsed time since the previous frame
    void update(double dt);

    // Read-only state access (the rendering layer only needs these)
    const Board& board() const { return board_; }
    const Piece& current() const { return cur_; }
    bool isGameOver() const { return gameOver_; }

    // Basic stats (UI / debugging)
    int score() const { return score_; }
    int lines() const { return lines_; }
    int level() const { return level_; }

    double clearFxT = 0.0;              // Remaining flash effect time (seconds)
    std::vector<int> clearFxRows;       // Cleared row indices (board row index)

    // Convenient access for rendering the next pieces (optional)
    const std::deque<PieceType>& nextQueue() const { return nextQueue_; }

private:
    // ===== core steps =====
    void refillNextIfNeeded();
    void spawnNext();
    bool tryApply(Action a);

    bool tryMove(const Piece& p, bool resetLockIfSuccess);
    bool stepDown(bool fromGravity);      // Move down by one row; returns whether it is still falling
    void hardDropAndLock();

    bool isGrounded() const;              // Whether the current piece is already touching the ground
    void lockNow();                       // Lock + clear lines + spawn next piece + check game over

    // ===== line clear / scoring =====
    std::vector<int> clearFullLines();    // Returns cleared rows (implemented using Board::at/set)
    void updateScoreOnClear(int cleared);

    // ===== helpers =====
    double gravityIntervalForLevel(int lv) const;
    int pieceId(PieceType t) const;       // ID written to the board when locked (used for rendering different colors)

private:
    Config cfg_;

    Board board_;
    Piece cur_;
    bool gameOver_ = false;

    // Input queue
    std::deque<Action> actionQueue_;

    // 7-bag and next queue
    std::deque<PieceType> nextQueue_;
    std::vector<PieceType> bag_;
    std::mt19937 rng_;

    // Timers
    double gravityTimer_ = 0.0;
    double lockTimer_ = 0.0;

    // Stats
    int score_ = 0;
    int lines_ = 0;
    int level_ = 1;
};