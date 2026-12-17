#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief 4x4 Token-Sliding Tic-Tac-Toe Board (#7).
 *
 * Each player begins with 4 tokens on opposite rows:
 *   Row 0: O  X  O  X
 *   Row 3: X  O  X  O
 * On each turn, a player slides one of their tokens orthogonally
 * (up, down, left, or right) into an adjacent empty cell using
 * bgf::Move<char>'s origin coordinates (from_x, from_y).
 * First player to align 3 tokens in a row, column, or diagonal wins.
 */
class FourByFourBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr int GRID_SIZE = 4;
    static constexpr int MAX_MOVES_DRAW = 100;

    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    static bool has_three_in_row(const std::vector<std::vector<char>>& mat, char symbol);
};

/**
 * @brief Smart AI player for 4x4 Tic-Tac-Toe using Alpha-Beta Minimax
 *        on cloned board states with undo_move backtracking.
 */
class FourByFourSmartPlayer : public bgf::Player<char> {
private:
    int max_depth_;

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& sim_board) const;
    void order_moves(bgf::Board<char>& sim_board,
                     std::vector<bgf::Move<char>>& moves,
                     char mover) const;
    int alphabeta(bgf::Board<char>& sim_board,
                  int depth_left,
                  int ply,
                  int alpha,
                  int beta,
                  bool is_maximizing) const;

public:
    FourByFourSmartPlayer(std::string name, char symbol, int max_depth = 5);

    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for 4x4 Token-Sliding Tic-Tac-Toe.
 */
class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
