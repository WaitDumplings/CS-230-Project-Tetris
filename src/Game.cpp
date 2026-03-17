#include "Game.h"
#include <algorithm>
#include <cassert>
#include <cmath>

// 7 blocks in total
static std::vector<PieceType> allTypes() {
    return {
        PieceType::O, PieceType::I, PieceType::S,
        PieceType::Z, PieceType::J, PieceType::L, PieceType::T
    };
}

Game::Game(const Config& cfg)
    : cfg_(cfg),
      board_(cfg.boardW, cfg.boardH),
      cur_(PieceType::O, 0, cfg.boardW / 2 - 1, true),
      rng_(std::random_device{}()) {
    refillNextIfNeeded();
    spawnNext();
}

void Game::enqueue(Action a) {
    if (gameOver_) return;
    actionQueue_.push_back(a);
}

double Game::gravityIntervalForLevel(int lv) const {
    double t = cfg_.gravityBase * std::pow(0.90, std::max(0, lv - 1));
    return std::max(cfg_.gravityMin, t);
}

int Game::pieceId(PieceType t) const {
    return static_cast<int>(t) + 1;
}

void Game::refillNextIfNeeded() {
    while ((int)nextQueue_.size() < cfg_.nextReserve) {
        if (bag_.empty()) {
            bag_ = allTypes();
            std::shuffle(bag_.begin(), bag_.end(), rng_);
        }
        nextQueue_.push_back(bag_.back());
        bag_.pop_back();
    }
}

void Game::spawnNext() {
    refillNextIfNeeded();
    PieceType t = nextQueue_.front();
    nextQueue_.pop_front();

    int spawnR = 0;
    int spawnC = board_.getCol() / 2 - 1;

    cur_ = Piece(t, spawnR, spawnC, true);

    gravityTimer_ = 0.0;
    lockTimer_ = 0.0;

    if (!board_.canPlace(cur_)) {
        gameOver_ = true;
    }

    refillNextIfNeeded();
}

bool Game::isGrounded() const {
    Piece down = cur_.moved(1, 0);
    return !board_.canPlace(down);
}

bool Game::tryMove(const Piece& p, bool resetLockIfSuccess) {
    if (!board_.canPlace(p)) return false;

    cur_ = p;

    if (resetLockIfSuccess) {
        lockTimer_ = 0.0;
    }
    return true;
}

bool Game::tryApply(Action a) {
    if (gameOver_) return false;

    switch (a) {
        case Action::Left:
            return tryMove(cur_.moved(0, -1), /*resetLockIfSuccess=*/true);

        case Action::Right:
            return tryMove(cur_.moved(0, 1), /*resetLockIfSuccess=*/true);

        case Action::RotateCW: {
            Piece rot = cur_.rotatedCW();
            return tryMove(rot, /*resetLockIfSuccess=*/true);
        }

        case Action::SoftDrop:
            stepDown(/*fromGravity=*/false);
            return true;

        case Action::HardDrop:
            hardDropAndLock();
            return true;
    }
    return false;
}

bool Game::stepDown(bool fromGravity) {
    if (gameOver_) return false;

    Piece down = cur_.moved(1, 0);
    if (board_.canPlace(down)) {
        cur_ = down;

        lockTimer_ = 0.0;
        return true; // still falling
    }

    (void)fromGravity;
    return false;
}

void Game::hardDropAndLock() {
    if (gameOver_) return;

    while (true) {
        Piece down = cur_.moved(1, 0);
        if (!board_.canPlace(down)) break;
        cur_ = down;
    }
    lockNow();
}

void Game::lockNow() {
    if (gameOver_) return;

    board_.lockPiece(cur_, pieceId(cur_.getType()));

    auto rows = clearFullLines();
    int cleared = (int)rows.size();

    // flash white
    if (cleared > 0) {
        clearFxRows = rows;
        clearFxT = 0.3;  // flash time (s)
    }

    spawnNext();
}

std::vector<int> Game::clearFullLines() {
    int H = board_.getRow();
    int W = board_.getCol();

    std::vector<int> clearedRows;   // record cleared row indices

    int writeRow = H - 1;
    for (int r = H - 1; r >= 0; --r) {
        bool full = true;
        for (int c = 0; c < W; ++c) {
            if (board_.at(r, c) == 0) { full = false; break; }
        }

        if (!full) {
            if (writeRow != r) {
                for (int c = 0; c < W; ++c) {
                    board_.set(writeRow, c, board_.at(r, c));
                }
            }
            --writeRow;
        } else {
            clearedRows.push_back(r);
        }
    }

    for (int r = writeRow; r >= 0; --r) {
        for (int c = 0; c < W; ++c) {
            board_.set(r, c, 0);
        }
    }

    return clearedRows;
}

void Game::update(double dt) {
    if (gameOver_) return;
    if (dt < 0) return;

    // process player actions
    int processed = 0;
    while (!actionQueue_.empty() && processed < cfg_.maxActionsPerUpdate) {
        Action a = actionQueue_.front();
        actionQueue_.pop_front();
        tryApply(a);
        ++processed;
        if (gameOver_) return;
    }

    // gravity
    gravityTimer_ += dt;

    // Game Level: 1
    double interval = gravityIntervalForLevel(level_);

    while (gravityTimer_ >= interval) {
        gravityTimer_ -= interval;

        bool falling = stepDown(/*fromGravity=*/true);
        if (!falling) {
            // locked in stepDown
            break;
        }
    }

    // lock delay
    if (isGrounded()) {
        lockTimer_ += dt;
        if (lockTimer_ >= cfg_.lockDelay) {
            lockNow();
        }
    } else {
        lockTimer_ = 0.0;
    }
}