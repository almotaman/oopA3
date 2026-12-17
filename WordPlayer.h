#pragma once
#include "BoardGame_Framework.h"
#include "WordBoard.h"
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;

class WordRandomPlayer : public bgf::Player<char> {
public:
    WordRandomPlayer(string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::RANDOM) {}

    optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* realBoard = get_board_ptr();
        if (realBoard == nullptr) return nullopt;

        vector<bgf::Move<char>> cells = realBoard->get_valid_moves('A');
        if (cells.empty()) return nullopt;

        int index = rand() % cells.size();
        char letter = 'A' + rand() % 26;
        return bgf::Move<char>(cells[index].get_x(), cells[index].get_y(), letter);
    }
};

class WordSmartPlayer : public bgf::Player<char> {
private:
    int evaluate(const bgf::Board<char>& b, bool myTurn) {
        if (!WordBoard::canMakeWord(b.get_board_matrix())) return 0;
        if (myTurn) return 500;
        return -500;
    }

    int minimax(bgf::Board<char>& sim, int depth, bool myTurn) {
        vector<bgf::Move<char>> cells = sim.get_valid_moves('A');
        if (depth == 0 || cells.empty()) return evaluate(sim, myTurn);

        int best;
        if (myTurn) best = -1000000;
        else best = 1000000;

        for (int i = 0; i < cells.size(); i++) {
            for (char letter = 'A'; letter <= 'Z'; letter++) {
                bgf::Move<char> mv(cells[i].get_x(), cells[i].get_y(), letter);
                sim.update_board(mv);

                int score;
                if (sim.is_win(*this)) {
                    if (myTurn) score = 1000 + depth;
                    else score = -1000 - depth;
                }
                else {
                    score = minimax(sim, depth - 1, !myTurn);
                }
                sim.undo_move(mv);

                if (myTurn && score > best) best = score;
                if (!myTurn && score < best) best = score;
            }
        }
        return best;
    }

public:
    WordSmartPlayer(string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* realBoard = get_board_ptr();
        if (realBoard == nullptr) return nullopt;

        unique_ptr<bgf::Board<char>> sim = realBoard->clone();
        vector<bgf::Move<char>> cells = sim->get_valid_moves('A');
        if (cells.empty()) return nullopt;

        int depth = 2;
        if (cells.size() <= 3) depth = cells.size();

        int bestScore = -1000000;
        vector<bgf::Move<char>> bestMoves;

        for (int i = 0; i < cells.size(); i++) {
            for (char letter = 'A'; letter <= 'Z'; letter++) {
                bgf::Move<char> mv(cells[i].get_x(), cells[i].get_y(), letter);
                sim->update_board(mv);

                int score;
                if (sim->is_win(*this)) score = 1000 + depth;
                else score = minimax(*sim, depth - 1, false);
                sim->undo_move(mv);

                if (score > bestScore) {
                    bestScore = score;
                    bestMoves.clear();
                }
                if (score == bestScore) bestMoves.push_back(mv);
            }
        }
        return bestMoves[rand() % bestMoves.size()];
    }
};