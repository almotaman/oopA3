#pragma once
#include <array>
#include <memory>
#include <optional>
#include <string>
#include "BoardGame_Framework.h"
using namespace std;

class WordConsoleUI : public bgf::ConsoleUI<char> {
private:
    shared_ptr<bgf::Player<char>> createPlayer(string label, char sym);

public:
    WordConsoleUI();
    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};