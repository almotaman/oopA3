// Minimal menu to try both individual games (merge these two cases into the team's unified menu)
#include "SUS.h"
#include "FourInRow.h"
int main() {
    int choice = 0;
    std::cout << "1. SUS\n2. Four-in-a-row\n> ";
    std::cin >> choice;
    if (choice == 1) run_sus_game();
    else if (choice == 2) run_four_in_row_game();
    return 0;
}
