//
// Created by amotaman abdalbagy on 12/8/2026.
//
#pragma once
#include <array>
#include <memory>
#include <optional>
#include "BoardGame_Framework.h"
using namespace std;
class InfinityConsoleUI : public bgf::ConsoleUI<char> {
    public:
    InfinityConsoleUI();
    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
