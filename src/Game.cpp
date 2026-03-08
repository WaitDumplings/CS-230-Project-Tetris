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

Game::Game() : Game(Config{}) {}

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
    // 简单的 level->interval：每升一级加速 10%，并有下限
    // 你后面可以换成更贴近官方的表
    double t = cfg_.gravityBase * std::pow(0.90, std::max(0, lv - 1));
    return std::max(cfg_.gravityMin, t);
}

int Game::pieceId(PieceType t) const {
    // 用 1..7，0 代表空
    return static_cast<int>(t) + 1;
}

void Game::refillNextIfNeeded() {
    while ((int)nextQueue_.size() < cfg_.nextReserve) {
        // 如果 bag 空了，就生成一个 7-bag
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

    // spawn 在顶中间；你后面可以加 hidden rows 或更精细的 spawn offset
    int spawnR = 0;
    int spawnC = board_.getCol() / 2 - 1;

    cur_ = Piece(t, spawnR, spawnC, true);

    gravityTimer_ = 0.0;
    lockTimer_ = 0.0;

    // spawn 放不下 => game over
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

    // 如果原本触底，玩家成功移动/旋转，重置 lock timer（实现 lock delay）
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
            // 先做最朴素的旋转失败就不旋（后面再加 wall-kick）
            Piece rot = cur_.rotatedCW();
            return tryMove(rot, /*resetLockIfSuccess=*/true);
        }

        case Action::SoftDrop:
            // 手动下移一格（不直接锁）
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

        // 下落过程中 lockTimer 不应该累积
        lockTimer_ = 0.0;
        return true; // still falling
    }

    // 不能下：触底
    // fromGravity 只是标注来源，这里不做差异逻辑（你以后想做“软降加分”可以用）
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
    updateScoreOnClear(cleared);

    // 触发闪白特效
    if (cleared > 0) {
        clearFxRows = rows;
        clearFxT = 0.15;  // 0.12~0.2 都行
    }

    spawnNext();
}

std::vector<int> Game::clearFullLines() {
    int H = board_.getRow();
    int W = board_.getCol();

    std::vector<int> clearedRows;   // 记录被清的行号（原始 r）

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

void Game::updateScoreOnClear(int cleared) {
    if (cleared <= 0) return;

    lines_ += cleared;

    // 简单 Tetris 计分：1/2/3/4 行
    // 以后你可以加入 soft drop/hard drop 加分、combo 等
    static const int base[5] = {0, 100, 300, 500, 800};
    score_ += base[cleared] * level_;

    // 每 10 行升一级
    level_ = 1 + (lines_ / 10);
}

void Game::update(double dt) {
    if (gameOver_) return;
    if (dt < 0) return;

    // 1) 处理输入队列（最多处理 N 个，避免一帧吞太多）
    int processed = 0;
    while (!actionQueue_.empty() && processed < cfg_.maxActionsPerUpdate) {
        Action a = actionQueue_.front();
        actionQueue_.pop_front();
        tryApply(a);
        ++processed;
        if (gameOver_) return;
    }

    // 2) 重力下落
    gravityTimer_ += dt;

    double interval = gravityIntervalForLevel(level_);
    while (gravityTimer_ >= interval) {
        gravityTimer_ -= interval;

        bool falling = stepDown(/*fromGravity=*/true);
        if (!falling) {
            // 已触底：开始 lock delay 计时
            break;
        }
    }

    // 3) lock delay：触底后累计时间，到点就锁
    if (isGrounded()) {
        lockTimer_ += dt;
        if (lockTimer_ >= cfg_.lockDelay) {
            lockNow();
        }
    } else {
        lockTimer_ = 0.0;
    }
}