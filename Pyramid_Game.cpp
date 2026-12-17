#include "Pyramid_Game.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {

constexpr int PYR_INF = 100000;
constexpr int PYR_WIN = 100;

// All 7 valid 3-in-a-row alignments on the 9-cell pyramid
constexpr int PYRAMID_LINES[7][3][2] = {
    {{1, 1}, {1, 2}, {1, 3}}, // middle row
    {{2, 0}, {2, 1}, {2, 2}}, // base left
    {{2, 1}, {2, 2}, {2, 3}}, // base center
    {{2, 2}, {2, 3}, {2, 4}}, // base right
    {{0, 2}, {1, 2}, {2, 2}}, // center vertical
    {{0, 2}, {1, 1}, {2, 0}}, // left diagonal
    {{0, 2}, {1, 3}, {2, 4}}  // right diagonal
};

// Move ordering: center/peak cells first for faster alpha-beta pruning
constexpr int MOVE_ORDER[9][2] = {
    {1, 2}, {2, 2}, {0, 2},
    {1, 1}, {1, 3}, {2, 1},
    {2, 3}, {2, 0}, {2, 4}
};

} // namespace

// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(ROWS, COLS, INVALID) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (is_playable_cell(r, c)) {
                board[r][c] = BLANK;
            }
        }
    }
}

bool PyramidBoard::is_playable_cell(int r, int c) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return false;
    return c >= (2 - r) && c <= (2 + r);
}

bool PyramidBoard::has_three_in_row(const std::vector<std::vector<char>>& mat, char symbol) {
    if (symbol == BLANK || symbol == INVALID) return false;
    for (const auto& line : PYRAMID_LINES) {
        if (mat[line[0][0]][line[0][1]] == symbol &&
            mat[line[1][0]][line[1][1]] == symbol &&
            mat[line[2][0]][line[2][1]] == symbol) {
            return true;
        }
    }
    return false;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (sym != 'X' && sym != 'O') return false;
    if (!in_bounds(x, y) || !is_playable_cell(x, y)) return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_playable_cell(x, y)) return false;
    if (board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(board, player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return n_moves == PLAYABLE_CELLS &&
           !has_three_in_row(board, sym) &&
           !has_three_in_row(board, opp);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (const auto& pos : MOVE_ORDER) {
        int r = pos[0];
        int c = pos[1];
        if (board[r][c] == BLANK) {
            moves.emplace_back(r, c, symbol);
        }
    }
    return moves;
}

// ==================== PyramidSmartPlayer ====================

PyramidSmartPlayer::PyramidSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int PyramidSmartPlayer::alphabeta(bgf::Board<char>& sim_board,
                                  int ply,
                                  int alpha,
                                  int beta,
                                  bool is_maximizing) const {
    const auto& mat = sim_board.get_board_matrix();
    if (PyramidBoard::has_three_in_row(mat, this->symbol)) {
        return PYR_WIN - ply;
    }
    if (PyramidBoard::has_three_in_row(mat, opponent_symbol())) {
        return -PYR_WIN + ply;
    }

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) {
        return 0;
    }

    if (is_maximizing) {
        int best = -PYR_INF;
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int score = alphabeta(sim_board, ply + 1, alpha, beta, false);
            sim_board.undo_move(m);

            best = std::max(best, score);
            alpha = std::max(alpha, best);
            if (alpha >= beta) break;
        }
        return best;
    } else {
        int best = PYR_INF;
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int score = alphabeta(sim_board, ply + 1, alpha, beta, true);
            sim_board.undo_move(m);

            best = std::min(best, score);
            beta = std::min(beta, best);
            if (alpha >= beta) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> PyramidSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int alpha = -PYR_INF;
    int best_score = -PYR_INF;
    bgf::Move<char> best_move = candidates.front();

    for (const auto& m : candidates) {
        sim_board->update_board(m);
        int score = alphabeta(*sim_board, 1, alpha, PYR_INF, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== PyramidConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(5) {
}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() < PyramidBoard::ROWS || matrix[0].size() < PyramidBoard::COLS) return;

    std::cout << "\n";
    for (int r = 0; r < PyramidBoard::ROWS; ++r) {
        std::cout << "  ";
        for (int c = 0; c < PyramidBoard::COLS; ++c) {
            char v = matrix[r][c];
            if (!PyramidBoard::is_playable_cell(r, c) || v == PyramidBoard::INVALID) {
                std::cout << "      ";
            } else if (v == PyramidBoard::BLANK) {
                std::cout << "[" << r << "," << c << "] ";
            } else {
                std::cout << "[ " << v << " ] ";
            }
        }
        std::cout << "\n";
    }
    std::cout << "\n  [r,c] = free cell (enter: row col)\n\n";
}

std::shared_ptr<bgf::Player<char>> PyramidConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    switch (type) {
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<PyramidSmartPlayer>(name, symbol);
    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    std::cout << "\n=== Pyramid Tic-Tac-Toe ===\n"
              << "Pyramid board (1 + 3 + 5 cells). Align 3 horizontally, vertically, or diagonally to win.\n\n";

    return {
        create_player("Player 1 (X)", 'X'),
        create_player("Player 2 (O)", 'O')
    };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = 0, c = 0;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col: ";

    if (!(std::cin >> r >> c)) {
        if (std::cin.eof()) std::exit(0);
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(r, c, player.get_symbol());
}
