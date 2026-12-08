//
// Created by amotaman abdalbagy on 12/8/2026.
//
#include "Infinity_UI.h"
InfinityConsoleUI::InfinityConsoleUI() : bgf::ConsoleUI<char>(3) {}
array<shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    string p1_name = prompt_player_name("Player 1 (X)");
    bgf::PlayerType p1_type = prompt_player_type("Player 1 (X)");
    string p2_name = prompt_player_name("Player 2 (O)");
    bgf::PlayerType p2_type = prompt_player_type("Player 2 (O)");
    shared_ptr<bgf::Player<char>> p1 = (p1_type == bgf::PlayerType::RANDOM)
        ? make_shared<bgf::RandomPlayer<char>>(p1_name, 'X')
        : make_shared<bgf::Player<char>>(p1_name, 'X', p1_type);
    shared_ptr<bgf::Player<char>> p2 = (p2_type == bgf::PlayerType::RANDOM)
        ? make_shared<bgf::RandomPlayer<char>>(p2_name, 'O')
        : make_shared<bgf::Player<char>>(p2_name, 'O', p2_type);
    return {p1, p2};
}
optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = -1, y = -1;
    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-2): ";
    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter row and col (0-2): ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}