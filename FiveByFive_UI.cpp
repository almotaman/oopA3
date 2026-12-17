#include "FiveByFive_UI.h"
#include "FiveByFiveBoard.h"
#include "FiveByFivePlayer.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace std;

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

shared_ptr<bgf::Player<char>> FiveByFiveConsoleUI::createPlayer(string label, char sym) {
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM) {
        return make_shared<bgf::RandomPlayer<char>>(name, sym);
    }
    if (type == bgf::PlayerType::AI) {
        return make_shared<FiveByFiveSmartPlayer>(name, sym);
    }
    return make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
}

array<shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    cout << "\n5x5 Tic-Tac-Toe: the player with more three-in-a-row wins.\n";
    shared_ptr<bgf::Player<char>> p1 = createPlayer("Player 1 (X)", 'X');
    shared_ptr<bgf::Player<char>> p2 = createPlayer("Player 2 (O)", 'O');
    return { p1, p2 };
}

optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-4): ";
    while (!(cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter row and col (0-4): ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}

void FiveByFiveConsoleUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    cout << "Three-in-a-row   X: " << FiveByFiveBoard::countThrees(matrix, 'X')
         << "   O: " << FiveByFiveBoard::countThrees(matrix, 'O') << "\n";
}