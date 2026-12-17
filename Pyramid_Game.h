#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Pyramid Tic-Tac-Toe Board (#8).
 *
 * Stored in a 3x5 matrix where non-pyramid cells are marked '#' (INVALID):
 *   Row 0:         (0,2)
 *   Row 1:     (1,1)(1,2)(1,3)
 *   Row 2: (2,0)(2,1)(2,2)(2,3)(2,4)
 * Total playable squares = 9.
 * First player to align 3 marks horizontally, vertically, or diagonally wins.
 */
class PyramidBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr char INVALID = '#';
    static constexpr int ROWS = 3;
    static constexpr int COLS = 5;
    static constexpr int PLAYABLE_CELLS = 9;

    PyramidBoard();

    static bool is_playable_cell(int r, int c);
    static bool has_three_in_row(const std::vector<std::vector<char>>& mat, char symbol);

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Unbeatable Smart AI player for Pyramid Tic-Tac-Toe using
 *        full-depth Alpha-Beta Minimax on cloned board states.
 */
class PyramidSmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int alphabeta(bgf::Board<char>& sim_board,
                  int ply,
                  int alpha,
                  int beta,
                  bool is_maximizing) const;

public:
    PyramidSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for Pyramid Tic-Tac-Toe with pyramid-shaped ASCII layout.
 */
class PyramidConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    PyramidConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
