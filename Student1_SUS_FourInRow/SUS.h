#pragma once
// ============================================================================
//  Game #1 : SUS   (3x3, players keep ONE letter each, score points for S-U-S)
//  Built ONLY by inheriting from BoardGame_Framework.h (framework is untouched)
// ============================================================================
#include "BoardGame_Framework.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>

// ---------------------------------------------------------------------------
//  SUS_Board : the rules of the game.
//  Inherits bgf::Board<char>.  ' ' = empty cell, 'S' / 'U' = letters.
// ---------------------------------------------------------------------------
class SUS_Board : public bgf::Board<char> {
private:
    int score_S = 0;   // points earned by the player who owns letter 'S'
    int score_U = 0;   // points earned by the player who owns letter 'U'

    int& score_ref(char c) { return c == 'S' ? score_S : score_U; }

    // How many S-U-S sequences pass through cell (x,y) *that include this cell*.
    // Works for whatever letter is currently stored in the cell, so the same
    // function is used when placing (add points) and when undoing (remove them).
    int count_sus(int x, int y) const {
        char c = board[x][y];
        int count = 0;

        // The 4 line directions of a grid (the opposite directions are the same line)
        static const int D[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

        if (c == 'U') {
            // U must be the MIDDLE: one neighbour on each side must be 'S'.
            for (auto& d : D) {
                int ax = x - d[0], ay = y - d[1];
                int bx = x + d[0], by = y + d[1];
                if (in_bounds(ax, ay) && in_bounds(bx, by) &&
                    board[ax][ay] == 'S' && board[bx][by] == 'S')
                    ++count;
            }
        }
        else if (c == 'S') {
            // S must be an END: walk in all 8 directions looking for  S U S
            for (int dx = -1; dx <= 1; ++dx)
                for (int dy = -1; dy <= 1; ++dy) {
                    if (dx == 0 && dy == 0) continue;
                    int mx = x + dx,     my = y + dy;      // middle  (must be U)
                    int ex = x + 2 * dx, ey = y + 2 * dy;  // far end (must be S)
                    if (in_bounds(mx, my) && in_bounds(ex, ey) &&
                        board[mx][my] == 'U' && board[ex][ey] == 'S')
                        ++count;
                }
        }
        return count;
    }

public:
    SUS_Board() : bgf::Board<char>(3, 3, ' ') {}

    bool is_full() const { return n_moves == rows * columns; }

    int get_score(char letter) const { return letter == 'S' ? score_S : score_U; }

    // ----- Framework: core rules -------------------------------------------
    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x(), y = move.get_y();
        char c = move.get_symbol();
        if (c != 'S' && c != 'U') return false;       // only S or U allowed
        if (!in_bounds(x, y))     return false;
        if (board[x][y] != ' ')   return false;       // cell must be empty

        board[x][y] = c;
        ++n_moves;
        score_ref(c) += count_sus(x, y);              // the mover scores
        return true;
    }

    // Game ends when full: most SUS wins.  The engine asks these three in order.
    bool is_win(const bgf::Player<char>& p) const override {
        char me = p.get_symbol(), other = (me == 'S') ? 'U' : 'S';
        return is_full() && get_score(me) > get_score(other);
    }
    bool is_lose(const bgf::Player<char>& p) const override {
        char me = p.get_symbol(), other = (me == 'S') ? 'U' : 'S';
        return is_full() && get_score(me) < get_score(other);
    }
    bool is_draw(const bgf::Player<char>&) const override {
        return is_full() && get_score('S') == get_score('U');
    }

    // ----- Framework: optional methods used by Random + Smart AI -----------
    bool undo_move(const bgf::Move<char>& move) override {
        int x = move.get_x(), y = move.get_y();
        if (!in_bounds(x, y) || board[x][y] == ' ') return false;
        char c = board[x][y];
        score_ref(c) -= count_sus(x, y);              // take back the points FIRST
        board[x][y] = ' ';
        --n_moves;
        return true;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<SUS_Board>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < columns; ++j)
                if (board[i][j] == ' ') moves.emplace_back(i, j, symbol);
        return moves;
    }
};

// ---------------------------------------------------------------------------
//  SUS_AIPlayer : Smart AI = Minimax + Alpha-Beta pruning (backtracking).
//  Searches the WHOLE game (max 9 moves) and maximises  myScore - opponentScore.
// ---------------------------------------------------------------------------
class SUS_AIPlayer : public bgf::Player<char> {
private:
    static constexpr int INF = INT_MAX / 2;

    // Returns the best achievable (myScore - oppScore) from this position.
    int minimax(SUS_Board& b, bool my_turn, char me, char opp, int alpha, int beta) const {
        if (b.is_full()) return b.get_score(me) - b.get_score(opp);   // leaf

        char sym = my_turn ? me : opp;                  // letters are fixed per player
        auto moves = b.get_valid_moves(sym);

        if (my_turn) {                                  // MAX node
            int best = -INF;
            for (auto& m : moves) {
                b.update_board(m);                      // try
                best = std::max(best, minimax(b, false, me, opp, alpha, beta));
                b.undo_move(m);                         // backtrack
                alpha = std::max(alpha, best);
                if (alpha >= beta) break;               // prune
            }
            return best;
        }
        else {                                        // MIN node
            int best = INF;
            for (auto& m : moves) {
                b.update_board(m);
                best = std::min(best, minimax(b, true, me, opp, alpha, beta));
                b.undo_move(m);
                beta = std::min(beta, best);
                if (alpha >= beta) break;
            }
            return best;
        }
    }

public:
    SUS_AIPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        // boardPtr is const: make a private working copy so we can try moves.
        const SUS_Board* real = dynamic_cast<const SUS_Board*>(get_board_ptr());
        if (!real) return std::nullopt;
        SUS_Board sim = *real;

        char me = symbol, opp = (me == 'S') ? 'U' : 'S';
        auto moves = sim.get_valid_moves(me);
        if (moves.empty()) return std::nullopt;

        int best = -INF, alpha = -INF;
        bgf::Move<char> best_move = moves[0];
        for (auto& m : moves) {
            sim.update_board(m);
            int val = minimax(sim, false, me, opp, alpha, INF);
            sim.undo_move(m);
            if (val > best) { best = val; best_move = m; }
            alpha = std::max(alpha, best);
        }
        return best_move;
    }
};

// ---------------------------------------------------------------------------
//  SUS_UI : console input/output.  Inherits bgf::ConsoleUI<char>.
// ---------------------------------------------------------------------------
class SUS_UI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<SUS_Board> sus_board;   // only used to print the live scores

    std::shared_ptr<bgf::Player<char>> make_player(const std::string& name, char sym,
                                                   bgf::PlayerType type) {
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<SUS_AIPlayer>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }

public:
    explicit SUS_UI(std::shared_ptr<SUS_Board> b) : bgf::ConsoleUI<char>(3), sus_board(b) {}

    void display_board_matrix(const std::vector<std::vector<char>>& m) const override {
        bgf::ConsoleUI<char>::display_board_matrix(m);
        if (sus_board)
            std::cout << "Score ->  S: " << sus_board->get_score('S')
                      << "   U: " << sus_board->get_score('U') << "\n";
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::string n1 = prompt_player_name("Player 1");
        bgf::PlayerType t1 = prompt_player_type("Player 1");

        // Player 1 picks his letter; Player 2 automatically gets the other one.
        std::cout << "Player 1, choose your letter (S or U): ";
        char c = 'S';
        while (!(std::cin >> c) || (c = static_cast<char>(std::toupper(c)), c != 'S' && c != 'U')) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Please type S or U: ";
        }
        char c2 = (c == 'S') ? 'U' : 'S';
        std::cout << "Player 2 will play '" << c2 << "'.\n";

        std::string n2 = prompt_player_name("Player 2");
        bgf::PlayerType t2 = prompt_player_type("Player 2");

        return { make_player(n1, c, t1), make_player(n2, c2, t2) };
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& p) override {
        int r, c;
        std::cout << p.get_name() << " (" << p.get_symbol() << ") enter row and column (0-2): ";
        if (!(std::cin >> r >> c)) {
            if (std::cin.eof()) std::exit(0);          // input closed: stop instead of looping
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;                       // engine prints "Invalid move"
        }
        return bgf::Move<char>(r, c, p.get_symbol());  // board validates range/empty
    }
};

// Entry point used by the unified menu in main.cpp
inline void run_sus_game() {
    auto board = std::make_shared<SUS_Board>();
    auto ui = std::make_shared<SUS_UI>(board);
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}
