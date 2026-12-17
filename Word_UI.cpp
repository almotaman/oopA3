#include "Word_UI.h"
#include "WordBoard.h"
#include "WordPlayer.h"
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace std;

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

shared_ptr<bgf::Player<char>> WordConsoleUI::createPlayer(string label, char sym) {
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM) {
        return make_shared<WordRandomPlayer>(name, sym);
    }
    if (type == bgf::PlayerType::AI) {
        return make_shared<WordSmartPlayer>(name, sym);
    }
    return make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
}

array<shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    if (!WordBoard::dictionaryLoaded()) {
        cout << "\nWarning: dic.txt was not found, no word will be accepted.\n";
    }
    cout << "\nWord Tic-Tac-Toe: the player who makes a 3-letter word wins.\n";
    shared_ptr<bgf::Player<char>> p1 = createPlayer("Player 1", '1');
    shared_ptr<bgf::Player<char>> p2 = createPlayer("Player 2", '2');
    return { p1, p2 };
}

optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    cout << player.get_name() << ", enter row, col (0-2) and a letter: ";
    while (!(cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 || !isalpha(letter)) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');        cout << "Invalid input. Example: 1 2 A : ";
    }
    letter = toupper(letter);
    return bgf::Move<char>(x, y, letter);
}