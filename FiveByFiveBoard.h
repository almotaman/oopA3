#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
using namespace std;

class FiveByFiveBoard : public bgf::Board<char> {
public:
    FiveByFiveBoard() : bgf::Board<char>(5, 5, ' ') {}

    static char otherSymbol(char s) {
        if (s == 'X') return 'O';
        return 'X';
    }

    static int countWindows(const vector<vector<char>>& m, char s, int need) {
        int dr[4] = { 0, 1, 1, 1 };
        int dc[4] = { 1, 0, 1, -1 };
        int total = 0;
        for (int r = 0; r < 5; r++) {
            for (int c = 0; c < 5; c++) {
                for (int d = 0; d < 4; d++) {
                    int endR = r + 2 * dr[d];
                    int endC = c + 2 * dc[d];
                    if (endR < 0 || endR > 4 || endC < 0 || endC > 4) continue;
                    int mine = 0;
                    int empty = 0;
                    for (int k = 0; k < 3; k++) {
                        char cell = m[r + k * dr[d]][c + k * dc[d]];
                        if (cell == s) mine++;
                        else if (cell == ' ') empty++;
                    }
                    if (mine == need && mine + empty == 3) total++;
                }
            }
        }
        return total;
    }

    static int countThrees(const vector<vector<char>>& m, char s) {
        return countWindows(m, s, 3);
    }

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        char s = move.get_symbol();
        if (n_moves >= 24) return false;
        if (s != 'X' && s != 'O') return false;
        if (!in_bounds(x, y) || board[x][y] != ' ') return false;
        board[x][y] = s;
        n_moves++;
        return true;
    }

    bool undo_move(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        if (!in_bounds(x, y) || board[x][y] == ' ') return false;
        board[x][y] = ' ';
        n_moves--;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        if (n_moves < 24) return false;
        char s = player.get_symbol();
        return countThrees(board, s) > countThrees(board, otherSymbol(s));
    }

    bool is_lose(const bgf::Player<char>& player) const override {
        if (n_moves < 24) return false;
        char s = player.get_symbol();
        return countThrees(board, s) < countThrees(board, otherSymbol(s));
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        if (n_moves < 24) return false;
        char s = player.get_symbol();
        return countThrees(board, s) == countThrees(board, otherSymbol(s));
    }

    unique_ptr<bgf::Board<char>> clone() const override {
        return make_unique<FiveByFiveBoard>(*this);
    }

    vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        vector<bgf::Move<char>> moves;
        if (n_moves >= 24) return moves;
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                if (board[i][j] == ' ') moves.emplace_back(i, j, symbol);
            }
        }
        return moves;
    }
};