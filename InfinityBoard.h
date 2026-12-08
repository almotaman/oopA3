#pragma once
#include "BoardGame_Framework.h"
#include <deque>
#include <memory>
#include <utility>
#include <vector>

// Infinity Tic-Tac-Toe (3x3).
// Only the last 6 moves stay on the board (3 per player).
// When the 7th move is placed, the oldest move disappears, and so on.
class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::deque<std::pair<int, int>> order; // cells in the order they were played

public:
    InfinityBoard() : bgf::Board<char>(3, 3, BLANK) {}

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

        board[x][y] = move.get_symbol();
        order.push_back({ x, y });
        ++n_moves;

        // More than 6 marks on the board: remove the oldest one
        if (order.size() > 6) {
            board[order.front().first][order.front().second] = BLANK;
            order.pop_front();
        }
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        char s = player.get_symbol();
        for (int i = 0; i < 3; ++i) {
            if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true; // row
            if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true; // column
        }
        return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
               (board[0][2] == s && board[1][1] == s && board[2][0] == s);
    }

    // The game never ends in a draw because old marks keep disappearing
    bool is_draw(const bgf::Player<char>&) const override { return false; }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<InfinityBoard>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                if (board[i][j] == BLANK) moves.emplace_back(i, j, symbol);
        return moves;
    }
};
