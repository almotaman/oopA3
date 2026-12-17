#include "BoardGame_Framework.h"
#include "Diamond_Game.h"
#include "FiveByFiveBoard.h"
#include "FiveByFive_UI.h"
#include "FourByFour_Game.h"
#include "InfinityBoard.h"
#include "Infinity_UI.h"
#include "Misere_Game.h"
#include "NumericalBoard.h"
#include "NumericalUI.h"
#include "Pyramid_Game.h"
#include "WordBoard.h"
#include "Word_UI.h"
#include "XO_Game.h"

#include <cstdlib>
#include <ctime>
#include <iostream>
#include <limits>
#include <memory>

class GameMenu {
private:
    int choice = -1;

    void showMenu() const {
        std::cout << "\n=========================================\n";
        std::cout << "       FCAI Board Games Suite (Menu)\n";
        std::cout << "=========================================\n";
        std::cout << "  1. SUS Tic-Tac-Toe           [Pending Member 1]\n";
        std::cout << "  2. Four-in-a-Row             [Pending Member 1]\n";
        std::cout << "  3. 5x5 Tic-Tac-Toe\n";
        std::cout << "  4. Word Tic-Tac-Toe\n";
        std::cout << "  5. Misere Tic-Tac-Toe\n";
        std::cout << "  6. Diamond Tic-Tac-Toe\n";
        std::cout << "  7. 4x4 Token-Sliding Tic-Tac-Toe\n";
        std::cout << "  8. Pyramid Tic-Tac-Toe\n";
        std::cout << "  9. Numerical Tic-Tac-Toe     (Group)\n";
        std::cout << " 10. Infinity Tic-Tac-Toe      (Group)\n";
        std::cout << " 11. Group Game #3             [Pending Team]\n";
        std::cout << " 12. Classic X-O               (Framework Example)\n";
        std::cout << "  0. Exit\n";
        std::cout << "=========================================\n";
        std::cout << "Choose a game: ";
    }

    bool readChoice() {
        if (std::cin >> choice) {
            return true;
        }
        if (std::cin.eof()) {
            choice = 0;
            return true;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return false;
    }

    template <typename T, typename UI, typename Board>
    void playGame() {
        auto ui = std::make_shared<UI>();
        auto board = std::make_shared<Board>();
        auto players = ui->setup_players();
        bgf::GameEngine<T> game(board, players, ui);
        game.run();
    }

public:
    void run() {
        while (choice != 0) {
            showMenu();

            if (!readChoice()) {
                std::cout << "Invalid input. Please enter a number.\n";
                continue;
            }

            switch (choice) {
            case 1:
            case 2:
                std::cout << "\nThis game is pending upload from Member 1.\n";
                break;
            case 3:
                playGame<char, FiveByFiveConsoleUI, FiveByFiveBoard>();
                break;
            case 4:
                playGame<char, WordConsoleUI, WordBoard>();
                break;
            case 5:
                playGame<char, MisereConsoleUI, MisereBoard>();
                break;
            case 6:
                playGame<char, DiamondConsoleUI, DiamondBoard>();
                break;
            case 7:
                playGame<char, FourByFourConsoleUI, FourByFourBoard>();
                break;
            case 8:
                playGame<char, PyramidConsoleUI, PyramidBoard>();
                break;
            case 9:
                playGame<int, NumericalConsoleUI, NumericalBoard>();
                break;
            case 10:
                playGame<char, InfinityConsoleUI, InfinityBoard>();
                break;
            case 11:
                std::cout << "\nGroup Game #3 is pending team selection/upload.\n";
                break;
            case 12:
                playGame<char, XOConsoleUI, XOBoard>();
                break;
            case 0:
                std::cout << "Goodbye!\n";
                break;
            default:
                std::cout << "Invalid choice. Please select 0-12.\n";
                break;
            }
        }
    }
};

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    GameMenu menu;
    menu.run();
    return 0;
}