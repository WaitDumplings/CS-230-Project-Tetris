#include <iostream>
#include <chrono>
#include <thread>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

#include "Game.h"
#include "Board.h"
#include "Piece.h"

// ====== Terminal raw mode (non-canonical, no-echo) ======
class TerminalRawMode {
public:
    TerminalRawMode() {
        tcgetattr(STDIN_FILENO, &orig_);
        termios raw = orig_;
        raw.c_lflag &= ~(ICANON | ECHO); // no line buffering, no echo
        raw.c_cc[VMIN]  = 0;             // non-blocking read
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    }

    ~TerminalRawMode() {
        tcsetattr(STDIN_FILENO, TCSANOW, &orig_);
    }

private:
    termios orig_{};
};

// ====== Non-blocking key read ======
static bool readKey(char &ch) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);

    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 0;

    int rv = select(STDIN_FILENO + 1, &set, nullptr, nullptr, &tv);
    if (rv > 0 && FD_ISSET(STDIN_FILENO, &set)) {
        unsigned char c;
        ssize_t n = ::read(STDIN_FILENO, &c, 1);
        if (n == 1) {
            ch = static_cast<char>(c);
            return true;
        }
    }
    return false;
}

// '@' : falling piece; '#' : locked; '.' : empty
static void printWithPiece(const Board& board, const Piece& piece) {
    // clear
    std::cout << "\033[2J\033[H";

    for (int r = 0; r < board.getRow(); ++r) {
        for (int c = 0; c < board.getCol(); ++c) {
            char ch = (board.at(r, c) == 0) ? '.' : '#';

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
    TerminalRawMode raw; 
    Game::Config cfg;
    cfg.boardW = 10;
    cfg.boardH = 20;
    cfg.gravityBase = 0.5;   // move down / 0.5s
    cfg.lockDelay = 0.45;    // delay when lock
    cfg.maxActionsPerUpdate = 8;

    Game game(cfg);

    std::cout << "Controls: a=left, d=right, s=soft drop, w=rotate, space=hard drop, q=quit\n";
    std::cout << "Running at 60 FPS. Press keys anytime.\n";

    using clock = std::chrono::steady_clock;
    auto last = clock::now();

    const double targetFPS = 60.0;
    const auto frameTime = std::chrono::duration<double>(1.0 / targetFPS);

    while (!game.isGameOver()) {
        // 1) cal dt
        auto now = clock::now();
        std::chrono::duration<double> dt = now - last;
        last = now;

        // 2) load keys
        char ch;
        int safety = 0;
        while (readKey(ch) && safety++ < 64) {
            if (ch == 'q') return 0;

            if (ch == 'a') game.enqueue(Game::Action::Left);
            else if (ch == 'd') game.enqueue(Game::Action::Right);
            else if (ch == 's') game.enqueue(Game::Action::SoftDrop);
            else if (ch == 'w') game.enqueue(Game::Action::RotateCW);
            else if (ch == ' ') game.enqueue(Game::Action::HardDrop);
        }

        // 3) update
        game.update(dt.count());

        // 4) print env
        printWithPiece(game.board(), game.current());
        std::cout << "Score: " << game.score()
                  << "  Lines: " << game.lines()
                  << "  Level: " << game.level()
                  << "\n";

        // 5) fixed timestep
        auto after = clock::now();
        auto used = after - now;
        if (used < frameTime) {
            std::this_thread::sleep_for(frameTime - used);
        }
    }

    // Game over
    printWithPiece(game.board(), game.current());
    std::cout << "Game Over! Final Score: " << game.score() << "\n";
    return 0;
}