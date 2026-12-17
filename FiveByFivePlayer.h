#pragma once
#include "BoardGame_Framework.h"
#include "FiveByFiveBoard.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;

class FiveByFiveSmartPlayer : public bgf::Player<char> {
private:
    int evaluate(const bgf::Board<char>& b) {
        char opp = FiveByFiveBoard::otherSymbol(symbol);
        const vector<vector<char>>& m = b.get_board_matrix();
        int mine = FiveByFiveBoard::countThrees(m, symbol);
        int theirs = FiveByFiveBoard::countThrees(m, opp);
        if (b.get_n_moves() >= 24) return 1000 * (mine - theirs);
        int score = 100 * (mine - theirs);
        score += 5 * FiveByFiveBoard::countWindows(m, symbol, 2);
        score -= 5 * FiveByFiveBoard::countWindows(m, opp, 2);
        return score;
    }

    int minimax(bgf::Board<char>& sim, int depth, bool myTurn) {
        char s = symbol;
        if (!myTurn) s = FiveByFiveBoard::otherSymbol(symbol);
        vector<bgf::Move<char>> moves = sim.get_valid_moves(s);
        if (depth == 0 || moves.empty()) return evaluate(sim);

        int best;
        if (myTurn) best = -1000000;
        else best = 1000000;

        for (int i = 0; i < moves.size(); i++) {
            sim.update_board(moves[i]);
            int score = minimax(sim, depth - 1, !myTurn);
            sim.undo_move(moves[i]);
            if (myTurn && score > best) best = score;
            if (!myTurn && score < best) best = score;
        }
        return best;
    }

public:
    FiveByFiveSmartPlayer(string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* realBoard = get_board_ptr();
        if (realBoard == nullptr) return nullopt;

        unique_ptr<bgf::Board<char>> sim = realBoard->clone();
        vector<bgf::Move<char>> moves = sim->get_valid_moves(symbol);
        if (moves.empty()) return nullopt;

        int left = 24 - sim->get_n_moves();
        int depth = 4;
        if (left <= 8) depth = left;
        else if (left >= 20) depth = 3;

        int bestScore = -1000000;
        int bestIndex = 0;
        for (int i = 0; i < moves.size(); i++) {
            sim->update_board(moves[i]);
            int score = minimax(*sim, depth - 1, false);
            sim->undo_move(moves[i]);
            if (score > bestScore) {
                bestScore = score;
                bestIndex = i;
            }
        }
        return moves[bestIndex];
    }
};