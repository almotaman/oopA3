#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>
#include <string>
using namespace std;

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
private:
    shared_ptr<bgf::Player<int>> createPlayer(string label, int id);
    void showPrompt(const bgf::Player<int>& player);
    bool readNumbers(int& row, int& col, int& num);
    bool isValidMove(int row, int col, int num, bool isOdd);

public:
    NumericalConsoleUI();

    array<shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
    void display_board_matrix(const vector<vector<int>>& matrix) const override;
};