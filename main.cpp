#include "BoardGame_Framework.h"
#include "NumericalBoard.h"
#include "NumericalUI.h"
#include "Infinity_UI.h"
#include "InfinityBoard.h"
#include <iostream>
#include <limits>
using namespace std;

class GameMenu {
private:
    int choice;

    void showMenu() {
        cout << "\n==============================\n";
        cout << "   FCAI Board Games Menu\n";
        cout << "==============================\n";
        cout << "1. Numerical Tic-Tac-Toe\n";
        cout << "2. Infinity Tic-Tac-Toe\n";
        cout << "0. Exit\n";
        cout << "Choose a game: ";
    }

    bool readChoice() {
        if (cin >> choice) {
            return true;
        }
        if (cin.eof()) {
            choice = 0;
            return true;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return false;
    }

    template <typename T, typename UI, typename Board>
    void playGame() {
        auto ui = make_shared<UI>();
        auto board = make_shared<Board>();
        auto players = ui->setup_players();
        bgf::GameEngine<T> game(board, players, ui);
        game.run();
    }

public:
    GameMenu() : choice(-1) {}

    void run() {
        while (choice != 0) {
            showMenu();

            if (!readChoice()) {
                continue;
            }

            if (choice == 1) {
                playGame<int, NumericalConsoleUI, NumericalBoard>();
            }
            else if (choice == 2) {
                playGame<char, InfinityConsoleUI, InfinityBoard>();
            }
            else if (choice != 0) {
                cout << "Invalid choice.\n";
            }
        }
    }
};

int main() {
    GameMenu menu;
    menu.run();
    return 0;
}