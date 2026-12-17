#include "Memory_Game.h"

#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== MemoryBoard ====================

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MemoryBoard::has_three_in_row(const std::vector<std::vector<char>>& mat, char symbol) {
    if (symbol == BLANK || symbol == HIDDEN) return false;

    for (int i = 0; i < 3; ++i) {
        if ((mat[i][0] == symbol && mat[i][1] == symbol && mat[i][2] == symbol) ||
            (mat[0][i] == symbol && mat[1][i] == symbol && mat[2][i] == symbol)) {
            return true;
        }
    }

    return (mat[0][0] == symbol && mat[1][1] == symbol && mat[2][2] == symbol) ||
           (mat[0][2] == symbol && mat[1][1] == symbol && mat[2][0] == symbol);
}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (sym != 'X' && sym != 'O') return false;
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(board, player.get_symbol());
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return n_moves == 9 &&
           !has_three_in_row(board, sym) &&
           !has_three_in_row(board, opp);
}

std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    // Reveal the true marks once the game has ended so players can inspect the result
    if (n_moves == 9 || has_three_in_row(board, 'X') || has_three_in_row(board, 'O')) {
        return board;
    }

    std::vector<std::vector<char>> masked = board;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (masked[r][c] != BLANK) {
                masked[r][c] = HIDDEN;
            }
        }
    }
    return masked;
}

// ==================== MemoryConsoleUI ====================

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::shared_ptr<bgf::Player<char>> MemoryConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::AI) {
        std::cout << "Group game (#13 Memory) has no Smart AI; using Random Computer.\n";
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
    if (type == bgf::PlayerType::RANDOM) {
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    std::cout << "\n=== Memory Tic-Tac-Toe ===\n"
              << "Marks are hidden as '?' after placement! Align 3 hidden marks in a row to win.\n\n";

    return {
        create_player("Player 1 (X)", 'X'),
        create_player("Player 2 (O)", 'O')
    };
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = 0, c = 0;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col (0-2): ";

    if (!(std::cin >> r >> c)) {
        if (std::cin.eof()) std::exit(0);
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(r, c, player.get_symbol());
}
