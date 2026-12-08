#include "NumericalUI.h"
#include <iostream>
#include <limits>
using namespace std;

NumericalConsoleUI::NumericalConsoleUI() : bgf::ConsoleUI<int>(2) {}

shared_ptr<bgf::Player<int>> NumericalConsoleUI::createPlayer(string label, int id) {
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return make_shared<bgf::Player<int>>(name, id, bgf::PlayerType::HUMAN);
    }

    if (type == bgf::PlayerType::AI) {
        cout << "No smart AI for this game, using random player.\n";
    }
    return make_shared<bgf::RandomPlayer<int>>(name, id);
}

array<shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<int>>, 2> players;
    players[0] = createPlayer("Player 1 (odd)", 1);
    players[1] = createPlayer("Player 2 (even)", 2);
    return players;
}

void NumericalConsoleUI::showPrompt(const bgf::Player<int>& player) {
    cout << "\n" << player.get_name();
    if (player.get_symbol() == 1) {
        cout << " (odd: 1 3 5 7 9)\n";
    }
    else {
        cout << " (even: 2 4 6 8)\n";
    }
    cout << "Enter row, col (0-2) and number: ";
}

bool NumericalConsoleUI::readNumbers(int& row, int& col, int& num) {
    while (!(cin >> row >> col >> num)) {
        if (cin.eof()) {
            return false;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter three numbers: ";
    }
    return true;
}

bool NumericalConsoleUI::isValidMove(int row, int col, int num, bool isOdd) {
    if (row < 0 || row > 2 || col < 0 || col > 2) {
        cout << "Row and col must be between 0 and 2.\n";
        return false;
    }

    if (num < 1 || num > 9) {
        cout << "Number must be between 1 and 9.\n";
        return false;
    }

    bool numIsOdd = (num % 2 == 1);
    if (numIsOdd != isOdd) {
        if (isOdd) {
            cout << "You must use an odd number.\n";
        }
        else {
            cout << "You must use an even number.\n";
        }
        return false;
    }

    return true;
}

optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool isOdd = (player.get_symbol() == 1);
    int row, col, num;

    while (true) {
        showPrompt(player);

        if (!readNumbers(row, col, num)) {
            return nullopt;
        }

        if (isValidMove(row, col, num, isOdd)) {
            break;
        }
    }

    return bgf::Move<int>(row, col, num);
}

void NumericalConsoleUI::display_board_matrix(const vector<vector<int>>& matrix) const {
    cout << "\n     0   1   2\n";
    cout << "   -------------\n";

    for (size_t i = 0; i < matrix.size(); i++) {
        cout << " " << i << " |";
        for (size_t j = 0; j < matrix[i].size(); j++) {
            if (matrix[i][j] == 0) {
                cout << "   |";
            }
            else {
                cout << " " << matrix[i][j] << " |";
            }
        }
        cout << "\n   -------------\n";
    }
    cout << endl;
}