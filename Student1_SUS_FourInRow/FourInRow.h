#pragma once
// ============================================================================
//  Game #2 : Four-in-a-row   (6 rows x 7 columns, pieces fall to the lowest row)
//  Built ONLY by inheriting from BoardGame_Framework.h (framework is untouched)
// ============================================================================
#include "BoardGame_Framework.h"
#include <algorithm>
#include <climits>
#include <cstdlib>

// ---------------------------------------------------------------------------
//  FourInRow_Board : the rules.  Row 0 is the TOP, row 5 is the BOTTOM.
//  A move only really needs the COLUMN (move.get_y()); the board decides the row.
// ---------------------------------------------------------------------------
class FourInRow_Board : public bgf::Board<char> {
public:
    FourInRow_Board() : bgf::Board<char>(6, 7, ' ') {}

    // Lowest empty row of a column, or -1 if the column is full / out of range.
    int landing_row(int col) const {
        if (col < 0 || col >= columns) return -1;
        for (int r = rows - 1; r >= 0; --r)
            if (board[r][col] == ' ') return r;
        return -1;
    }
    bool is_column_full(int col) const { return landing_row(col) == -1; }

    // True if `s` has four in a row (horizontal, vertical or either diagonal).
    bool has_four(char s) const {
        static const int D[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < columns; ++c)
                for (auto& d : D) {
                    int er = r + 3 * d[0], ec = c + 3 * d[1];     // far end of the 4 cells
                    if (!in_bounds(er, ec)) continue;
                    bool all = true;
                    for (int k = 0; k < 4 && all; ++k)
                        all = (board[r + k * d[0]][c + k * d[1]] == s);
                    if (all) return true;
                }
        return false;
    }

    // ----- Framework: core rules -------------------------------------------
    bool update_board(const bgf::Move<char>& move) override {
        if (move.get_symbol() == ' ') return false;
        int col = move.get_y();
        int row = landing_row(col);                 // gravity: ignore move.get_x()
        if (row < 0) return false;                  // full column or bad column
        board[row][col] = move.get_symbol();
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& p) const override { return has_four(p.get_symbol()); }

    bool is_draw(const bgf::Player<char>& p) const override {
        return n_moves == rows * columns && !is_win(p);
    }

    // ----- Framework: optional methods used by Random + Smart AI -----------
    // Undo = remove the TOP piece of that column (last one dropped there).
    bool undo_move(const bgf::Move<char>& move) override {
        int col = move.get_y();
        if (col < 0 || col >= columns) return false;
        for (int r = 0; r < rows; ++r)
            if (board[r][col] != ' ') { board[r][col] = ' '; --n_moves; return true; }
        return false;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<FourInRow_Board>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int c = 0; c < columns; ++c) {
            int r = landing_row(c);
            if (r >= 0) moves.emplace_back(r, c, symbol);
        }
        return moves;
    }
};

// ---------------------------------------------------------------------------
//  FourInRow_AIPlayer : Minimax + Alpha-Beta with a depth limit + heuristic.
//  (The full tree is far too big, so we look `max_depth` moves ahead.)
// ---------------------------------------------------------------------------
class FourInRow_AIPlayer : public bgf::Player<char> {
private:
    static constexpr int INF = INT_MAX / 2;
    static constexpr int WIN = 1000000;
    int max_depth;
    // Look at the centre columns first: better moves first => more pruning.
    static constexpr int ORDER[7] = { 3, 2, 4, 1, 5, 0, 6 };

    // Score one window of 4 cells from the AI's point of view.
    static int score_window(int mine, int theirs, int empty) {
        if (mine > 0 && theirs > 0) return 0;          // blocked window: worthless
        if (mine == 3 && empty == 1)   return 50;
        if (mine == 2 && empty == 2)   return 10;
        if (theirs == 3 && empty == 1) return -80;     // must block these
        if (theirs == 2 && empty == 2) return -10;
        return 0;
    }

    // Heuristic for non-terminal positions at the depth limit.
    int evaluate(const FourInRow_Board& b, char me, char opp) const {
        int score = 0;
        int R = b.get_rows(), C = b.get_columns();

        for (int r = 0; r < R; ++r)                    // centre column is strongest
            if (b.get_cell(r, C / 2) == me)  score += 6;
            else if (b.get_cell(r, C / 2) == opp) score -= 6;

        static const int D[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < C; ++c)
                for (auto& d : D) {
                    if (!b.in_bounds(r + 3 * d[0], c + 3 * d[1])) continue;
                    int m = 0, o = 0, e = 0;
                    for (int k = 0; k < 4; ++k) {
                        char x = b.get_cell(r + k * d[0], c + k * d[1]);
                        if (x == me) ++m; else if (x == opp) ++o; else ++e;
                    }
                    score += score_window(m, o, e);
                }
        return score;
    }

    int minimax(FourInRow_Board& b, int depth, bool my_turn, char me, char opp,
                int alpha, int beta) const {
        // Terminal tests.  "+ depth" => prefer quick wins and slow losses.
        if (b.has_four(me))  return  WIN + depth;
        if (b.has_four(opp)) return -WIN - depth;
        if (b.get_n_moves() == b.get_rows() * b.get_columns()) return 0;   // draw
        if (depth == 0) return evaluate(b, me, opp);

        char sym = my_turn ? me : opp;
        int best = my_turn ? -INF : INF;
        for (int col : ORDER) {
            if (b.is_column_full(col)) continue;
            bgf::Move<char> m(b.landing_row(col), col, sym);
            b.update_board(m);                                     // try
            int val = minimax(b, depth - 1, !my_turn, me, opp, alpha, beta);
            b.undo_move(m);                                        // backtrack

            if (my_turn) { best = std::max(best, val); alpha = std::max(alpha, best); }
            else         { best = std::min(best, val); beta  = std::min(beta,  best); }
            if (alpha >= beta) break;                              // prune
        }
        return best;
    }

public:
    FourInRow_AIPlayer(std::string name, char symbol, int depth = 6)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth(depth) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const FourInRow_Board* real = dynamic_cast<const FourInRow_Board*>(get_board_ptr());
        if (!real) return std::nullopt;
        FourInRow_Board sim = *real;                  // private copy to experiment on

        char me = symbol, opp = (me == 'X') ? 'O' : 'X';
        int best = -INF, alpha = -INF;
        std::optional<bgf::Move<char>> best_move;

        for (int col : ORDER) {
            if (sim.is_column_full(col)) continue;
            bgf::Move<char> m(sim.landing_row(col), col, me);
            sim.update_board(m);
            int val = minimax(sim, max_depth - 1, false, me, opp, alpha, INF);
            sim.undo_move(m);
            if (val > best) { best = val; best_move = m; }
            alpha = std::max(alpha, best);
        }
        return best_move;
    }
};
constexpr int FourInRow_AIPlayer::ORDER[7];

// ---------------------------------------------------------------------------
//  FourInRow_UI : console input/output.
// ---------------------------------------------------------------------------
class FourInRow_UI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> make_player(const std::string& name, char sym,
                                                   bgf::PlayerType type) {
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<FourInRow_AIPlayer>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }

public:
    FourInRow_UI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::string n1 = prompt_player_name("Player 1 (X, moves first)");
        bgf::PlayerType t1 = prompt_player_type("Player 1");
        std::string n2 = prompt_player_name("Player 2 (O)");
        bgf::PlayerType t2 = prompt_player_type("Player 2");
        return { make_player(n1, 'X', t1), make_player(n2, 'O', t2) };
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& p) override {
        int col;
        std::cout << p.get_name() << " (" << p.get_symbol() << ") choose a column (0-6): ";
        if (!(std::cin >> col)) {
            if (std::cin.eof()) std::exit(0);          // input closed: stop instead of looping
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        // Row is irrelevant (gravity) - the board finds the lowest empty row.
        return bgf::Move<char>(0, col, p.get_symbol());
    }
};

// Entry point used by the unified menu in main.cpp
inline void run_four_in_row_game() {
    auto board = std::make_shared<FourInRow_Board>();
    auto ui = std::make_shared<FourInRow_UI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}
