#pragma once
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "BoardGame_Framework.h"
using namespace std;

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
private:
    shared_ptr<bgf::Player<char>> createPlayer(string label, char sym);

public:
    FiveByFiveConsoleUI();
    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const vector<vector<char>>& matrix) const override;
};