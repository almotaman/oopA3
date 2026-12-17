#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Memory Tic-Tac-Toe Board (#13 - Group Game, No Smart AI).
 *
 * Played on a 3x3 grid where every placed mark ('X' or 'O') is stored
 * internally in `board`, while `get_display_matrix()` hides occupied
 * cells as '?' during active play so players must rely on memory.
 * Once a win or draw is reached, `get_display_matrix()` reveals the board.
 */
class MemoryBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN = '?';

    MemoryBoard();

    static bool has_three_in_row(const std::vector<std::vector<char>>& mat, char symbol);

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};

/**
 * @brief Console UI for Memory Tic-Tac-Toe (Human or Random Computer).
 */
class MemoryConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
