#include "Misere_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>



namespace {

constexpr int MISERE_LINES[8][6] = {
    {0, 0, 0, 1, 0, 2}, {1, 0, 1, 1, 1, 2}, {2, 0, 2, 1, 2, 2},  // rows
    {0, 0, 1, 0, 2, 0}, {0, 1, 1, 1, 2, 1}, {0, 2, 1, 2, 2, 2},  // columns
    {0, 0, 1, 1, 2, 2}, {0, 2, 1, 1, 2, 0}                       // diagonals
};
}  

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;        // outside the 3x3 grid
    if (board[x][y] != BLANK) return false;    // cell already used
    if (move.get_symbol() == BLANK) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool MisereBoard::has_three_in_row(char symbol) const {
    if (symbol == BLANK) return false;
    for (const auto& L : MISERE_LINES) {
        if (board[L[0]][L[1]] == symbol &&
            board[L[2]][L[3]] == symbol &&
            board[L[4]][L[5]] == symbol)
            return true;
    }
    return false;
}

bool MisereBoard::any_three_in_row() const {
    for (const auto& L : MISERE_LINES) {
        char a = board[L[0]][L[1]];
        if (a != BLANK && a == board[L[2]][L[3]] && a == board[L[4]][L[5]])
            return true;
    }
    return false;
}

bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;  // nobody wins by completing a line in Misere
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == rows * columns && !any_three_in_row();
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y)) return false;
    if (board[x][y] != move.get_symbol()) return false;  

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);  // copy constructor = deep copy
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}



MisereSmartPlayer::MisereSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

char MisereSmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

std::optional<bgf::Move<char>> MisereSmartPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;


    std::unique_ptr<bgf::Board<char>> work = boardPtr->clone();
    if (!work) return std::nullopt;


    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    std::vector<bgf::Move<char>> moves = work->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves.front();

    for (const auto& m : moves) {
        work->update_board(m);                              
        int score = minimax(*work, opponent, 1, false);     
        work->undo_move(m);                                 

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}



int MisereSmartPlayer::minimax(bgf::Board<char>& board,
                               const bgf::Player<char>& opponent,
                               int depth,
                               bool ai_turn) const {
    if (board.is_lose(*this))     return -10 + depth;
    if (board.is_lose(opponent))  return  10 - depth;

    char mover = ai_turn ? symbol : opponent.get_symbol();
    std::vector<bgf::Move<char>> moves = board.get_valid_moves(mover);
    if (moves.empty()) return 0;  

    if (ai_turn) {                      
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            board.update_board(m);
            best = std::max(best, minimax(board, opponent, depth + 1, false));
            board.undo_move(m);
        }
        return best;
    } else {                            
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            board.update_board(m);
            best = std::min(best, minimax(board, opponent, depth + 1, true));
            board.undo_move(m);
        }
        return best;
    }
}


MisereConsoleUI::MisereConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::shared_ptr<bgf::Player<char>> MisereConsoleUI::create_player(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<MisereSmartPlayer>(name, symbol);
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    std::cout << "=== Misere Tic-Tac-Toe ===\n"
              << "Rule: whoever makes 3 in a row LOSES!\n\n";

    std::string name1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    return { create_player(name1, 'X', type1), create_player(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row = 0, col = 0;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter row and column (0-2): ";

    if (!(std::cin >> row >> col)) {        
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;                
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}
