#include "FourByFour_Game.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {

constexpr int INF_SCORE = 1000000;
constexpr int WIN_SCORE = 10000;

constexpr int ORTHO_DR[4] = { -1, 1, 0, 0 };
constexpr int ORTHO_DC[4] = { 0, 0, -1, 1 };

constexpr int LINE_DR[4] = { 0, 1, 1, 1 };
constexpr int LINE_DC[4] = { 1, 0, 1, -1 };

} // namespace

// ==================== FourByFourBoard ====================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(GRID_SIZE, GRID_SIZE, BLANK) {
    // Initial alternating token placement on rows 0 and 3
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::has_three_in_row(const std::vector<std::vector<char>>& mat, char symbol) {
    if (symbol == BLANK) return false;

    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c = 0; c < GRID_SIZE; ++c) {
            for (int d = 0; d < 4; ++d) {
                int end_r = r + 2 * LINE_DR[d];
                int end_c = c + 2 * LINE_DC[d];
                if (end_r < 0 || end_r >= GRID_SIZE || end_c < 0 || end_c >= GRID_SIZE) {
                    continue;
                }
                if (mat[r][c] == symbol &&
                    mat[r + LINE_DR[d]][c + LINE_DC[d]] == symbol &&
                    mat[end_r][end_c] == symbol) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (sym != 'X' && sym != 'O') return false;
    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[fx][fy] != sym || board[tx][ty] != BLANK) return false;

    int manhattan = std::abs(tx - fx) + std::abs(ty - fy);
    if (manhattan != 1) return false; // Orthogonal single-step slides only

    board[fx][fy] = BLANK;
    board[tx][ty] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[tx][ty] != sym || board[fx][fy] != BLANK) return false;
    if (std::abs(tx - fx) + std::abs(ty - fy) != 1) return false;

    board[tx][ty] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(board, player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    if (has_three_in_row(board, sym) || has_three_in_row(board, opp)) {
        return false;
    }
    return n_moves >= MAX_MOVES_DRAW || get_valid_moves(opp).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (symbol != 'X' && symbol != 'O') return moves;

    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c = 0; c < GRID_SIZE; ++c) {
            if (board[r][c] != symbol) continue;
            for (int d = 0; d < 4; ++d) {
                int nr = r + ORTHO_DR[d];
                int nc = c + ORTHO_DC[d];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                    moves.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

// ==================== FourByFourSmartPlayer ====================

FourByFourSmartPlayer::FourByFourSmartPlayer(std::string name, char symbol, int max_depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
      max_depth_(max_depth) {
}

char FourByFourSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourSmartPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    const auto& mat = sim_board.get_board_matrix();
    const char me = this->symbol;
    const char opp = opponent_symbol();

    int score = 0;

    // Score all 24 three-cell windows
    for (int r = 0; r < FourByFourBoard::GRID_SIZE; ++r) {
        for (int c = 0; c < FourByFourBoard::GRID_SIZE; ++c) {
            for (int d = 0; d < 4; ++d) {
                int end_r = r + 2 * LINE_DR[d];
                int end_c = c + 2 * LINE_DC[d];
                if (end_r < 0 || end_r >= FourByFourBoard::GRID_SIZE ||
                    end_c < 0 || end_c >= FourByFourBoard::GRID_SIZE) {
                    continue;
                }

                int my_count = 0;
                int opp_count = 0;
                for (int k = 0; k < 3; ++k) {
                    char cell = mat[r + k * LINE_DR[d]][c + k * LINE_DC[d]];
                    if (cell == me) ++my_count;
                    else if (cell == opp) ++opp_count;
                }

                if (opp_count == 0) {
                    if (my_count == 2) score += 30;
                    else if (my_count == 1) score += 4;
                } else if (my_count == 0) {
                    if (opp_count == 2) score -= 35;
                    else if (opp_count == 1) score -= 4;
                }
            }
        }
    }

    // Center 2x2 squares provide higher mobility and more winning alignments
    for (int r = 1; r <= 2; ++r) {
        for (int c = 1; c <= 2; ++c) {
            if (mat[r][c] == me) score += 6;
            else if (mat[r][c] == opp) score -= 6;
        }
    }

    return score;
}

void FourByFourSmartPlayer::order_moves(bgf::Board<char>& sim_board,
                                        std::vector<bgf::Move<char>>& moves,
                                        char mover) const {
    auto move_priority = [&](const bgf::Move<char>& m) {
        int priority = 0;
        if (sim_board.update_board(m)) {
            if (FourByFourBoard::has_three_in_row(sim_board.get_board_matrix(), mover)) {
                priority += 1000;
            }
            sim_board.undo_move(m);
        }
        int tx = m.get_x();
        int ty = m.get_y();
        if (tx >= 1 && tx <= 2 && ty >= 1 && ty <= 2) {
            priority += 10;
        }
        return priority;
    };

    std::vector<std::pair<int, bgf::Move<char>>> scored;
    scored.reserve(moves.size());
    for (const auto& m : moves) {
        scored.emplace_back(move_priority(m), m);
    }
    std::stable_sort(scored.begin(), scored.end(),
                     [](const auto& a, const auto& b) { return a.first > b.first; });
    for (size_t i = 0; i < moves.size(); ++i) {
        moves[i] = scored[i].second;
    }
}

int FourByFourSmartPlayer::alphabeta(bgf::Board<char>& sim_board,
                                     int depth_left,
                                     int ply,
                                     int alpha,
                                     int beta,
                                     bool is_maximizing) const {
    const auto& mat = sim_board.get_board_matrix();
    if (FourByFourBoard::has_three_in_row(mat, this->symbol)) {
        return WIN_SCORE - ply;
    }
    if (FourByFourBoard::has_three_in_row(mat, opponent_symbol())) {
        return -WIN_SCORE + ply;
    }
    if (sim_board.get_n_moves() >= FourByFourBoard::MAX_MOVES_DRAW) {
        return 0;
    }

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) return 0;

    if (depth_left <= 0) {
        return evaluate(sim_board);
    }

    order_moves(sim_board, moves, mover);

    if (is_maximizing) {
        int best = -INF_SCORE;
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int score = alphabeta(sim_board, depth_left - 1, ply + 1, alpha, beta, false);
            sim_board.undo_move(m);

            best = std::max(best, score);
            alpha = std::max(alpha, best);
            if (alpha >= beta) break;
        }
        return best;
    } else {
        int best = INF_SCORE;
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int score = alphabeta(sim_board, depth_left - 1, ply + 1, alpha, beta, true);
            sim_board.undo_move(m);

            best = std::min(best, score);
            beta = std::min(beta, best);
            if (alpha >= beta) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    order_moves(*sim_board, candidates, this->symbol);

    int alpha = -INF_SCORE;
    int best_score = -INF_SCORE;
    bgf::Move<char> best_move = candidates.front();

    for (const auto& m : candidates) {
        sim_board->update_board(m);
        int score = alphabeta(*sim_board, max_depth_ - 1, 1, alpha, INF_SCORE, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::shared_ptr<bgf::Player<char>> FourByFourConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    switch (type) {
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<FourByFourSmartPlayer>(name, symbol);
    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    std::cout << "\n=== 4x4 Token-Sliding Tic-Tac-Toe ===\n"
              << "Slide one of your tokens orthogonally (up/down/left/right) into an empty adjacent cell.\n"
              << "First player to align 3 tokens in a row, column, or diagonal wins.\n\n";

    return {
        create_player("Player 1 (X)", 'X'),
        create_player("Player 2 (O)", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx = 0, fy = 0, tx = 0, ty = 0;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter from_row from_col to_row to_col (0-3): ";

    if (!(std::cin >> fx >> fy >> tx >> ty)) {
        if (std::cin.eof()) std::exit(0);
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
