#pragma once
#include "BoardGame_Framework.h"
#include <algorithm>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <vector>
using namespace std;

class WordBoard : public bgf::Board<char> {
private:
    static inline set<string> words;
    static inline bool loaded = false;

    static void loadWords() {
        loaded = true;
        string paths[3] = { "dic.txt", "../dic.txt", "../../dic.txt" };
        for (int p = 0; p < 3; p++) {
            ifstream file(paths[p]);
            if (!file) continue;
            string w;
            while (file >> w) {
                if (w.size() != 3) continue;
                for (int i = 0; i < 3; i++) w[i] = toupper(w[i]);
                words.insert(w);
            }
            if (!words.empty()) break;
        }
    }

    static bool isWord(char a, char b, char c) {
        string w = "";
        w += a;
        w += b;
        w += c;
        if (words.count(w) > 0) return true;
        reverse(w.begin(), w.end());
        return words.count(w) > 0;
    }

public:
    WordBoard() : bgf::Board<char>(3, 3, ' ') {
        if (!loaded) loadWords();
    }

    static bool dictionaryLoaded() {
        return !words.empty();
    }

    static bool hasWord(const vector<vector<char>>& m) {
        for (int i = 0; i < 3; i++) {
            if (isWord(m[i][0], m[i][1], m[i][2])) return true;
            if (isWord(m[0][i], m[1][i], m[2][i])) return true;
        }
        if (isWord(m[0][0], m[1][1], m[2][2])) return true;
        if (isWord(m[0][2], m[1][1], m[2][0])) return true;
        return false;
    }

    static bool canMakeWord(const vector<vector<char>>& m) {
        int lines[8][3][2] = {
            {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
            {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
            {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
        };
        for (int l = 0; l < 8; l++) {
            char cells[3];
            int emptyCount = 0;
            int emptyPos = 0;
            for (int k = 0; k < 3; k++) {
                cells[k] = m[lines[l][k][0]][lines[l][k][1]];
                if (cells[k] == ' ') {
                    emptyCount++;
                    emptyPos = k;
                }
            }
            if (emptyCount != 1) continue;
            for (char letter = 'A'; letter <= 'Z'; letter++) {
                cells[emptyPos] = letter;
                if (isWord(cells[0], cells[1], cells[2])) return true;
            }
        }
        return false;
    }

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        char letter = move.get_symbol();
        if (!in_bounds(x, y) || board[x][y] != ' ') return false;
        if (letter < 'A' || letter > 'Z') return false;
        board[x][y] = letter;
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
        return hasWord(board);
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        return n_moves == 9 && !hasWord(board);
    }

    unique_ptr<bgf::Board<char>> clone() const override {
        return make_unique<WordBoard>(*this);
    }

    vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        vector<bgf::Move<char>> moves;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == ' ') moves.emplace_back(i, j, symbol);
            }
        }
        return moves;
    }
};