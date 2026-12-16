#include "Diamond_Game.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

DiamondBoard::DiamondBoard() : bgf::Board<char>(SIZE, SIZE, INVALID) {

    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c)
            if (is_playable_cell(r, c))
                board[r][c] = BLANK;
}

bool DiamondBoard::is_playable_cell(int r, int c) {
    if (r < 0 || r >= SIZE || c < 0 || c >= SIZE) return false;
    return std::abs(r - CENTER) + std::abs(c - CENTER) <= 2;
}

const std::vector<DiamondLine>& DiamondBoard::lines() {

    static const std::vector<DiamondLine> all = [] {
        std::vector<DiamondLine> result;
        const int DR[4] = {0, 1, 1, 1};     
        const int DC[4] = {1, 0, 1, -1};    

        for (int dir = 0; dir < 4; ++dir)
            for (int len = 3; len <= 4; ++len)
                for (int r = 0; r < SIZE; ++r)
                    for (int c = 0; c < SIZE; ++c) {
                        DiamondLine line{};
                        line.dir = dir;
                        line.len = len;
                        bool ok = true;
                        for (int k = 0; k < len && ok; ++k) {
                            line.r[k] = r + k * DR[dir];
                            line.c[k] = c + k * DC[dir];
                            ok = is_playable_cell(line.r[k], line.c[k]);
                        }
                        if (ok) result.push_back(line);
                    }
        return result;
    }();
    return all;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (!is_playable_cell(x, y)) return false;      
    if (board[x][y] != BLANK) return false;         // already taken
    if (move.get_symbol() == BLANK || move.get_symbol() == INVALID) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    const char s = player.get_symbol();

    
    bool has3[4] = {false, false, false, false};
    bool has4[4] = {false, false, false, false};

    for (const DiamondLine& line : lines()) {
        bool all_mine = true;
        for (int k = 0; k < line.len && all_mine; ++k)
            all_mine = (board[line.r[k]][line.c[k]] == s);

        if (all_mine) {
            if (line.len == 3) has3[line.dir] = true;
            else               has4[line.dir] = true;
        }
    }

    
    for (int d4 = 0; d4 < 4; ++d4)
        for (int d3 = 0; d3 < 4; ++d3)
            if (d4 != d3 && has4[d4] && has3[d3])
                return true;
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == PLAYABLE_CELLS && !is_win(player);
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!is_playable_cell(x, y)) return false;
    if (board[x][y] != move.get_symbol()) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c)
            if (is_playable_cell(r, c) && board[r][c] == BLANK)   // '#' never added
                moves.emplace_back(r, c, symbol);
    return moves;
}




namespace {
constexpr int WIN_SCORE = 1000;
constexpr int INF = 1000000;


constexpr int W3[4] = {0, 1, 4, 10};        
constexpr int W4[5] = {0, 1, 3, 8, 20};     
constexpr int CENTER_BONUS = 6;             
constexpr int FORK_BONUS = 5;               
int distance_to_center(const bgf::Move<char>& m) {
    return std::abs(m.get_x() - DiamondBoard::CENTER) +
           std::abs(m.get_y() - DiamondBoard::CENTER);
}


void order_moves(std::vector<bgf::Move<char>>& moves) {
    std::stable_sort(moves.begin(), moves.end(),
                     [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                         return distance_to_center(a) < distance_to_center(b);
                     });
}

int count_bits(int v) {
    int n = 0;
    while (v) { n += v & 1; v >>= 1; }
    return n;
}
}  // namespace

DiamondSmartPlayer::DiamondSmartPlayer(std::string name, char symbol, int max_depth)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth_(max_depth) {}

char DiamondSmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

std::optional<bgf::Move<char>> DiamondSmartPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> work = boardPtr->clone();
    if (!work) return std::nullopt;

    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    std::vector<bgf::Move<char>> moves = work->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;
    order_moves(moves);

    int alpha = -INF;
    int best_score = -INF;
    bgf::Move<char> best_move = moves.front();

    for (const auto& m : moves) {
        work->update_board(m);
        int score = search(*work, opponent, max_depth_ - 1, 1, alpha, INF, false);
        work->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

int DiamondSmartPlayer::search(bgf::Board<char>& board,
                               const bgf::Player<char>& opponent,
                               int depth_left, int ply,
                               int alpha, int beta,
                               bool ai_turn) const {

    if (board.is_win(*this))    return  WIN_SCORE - ply;
    if (board.is_win(opponent)) return -WIN_SCORE + ply;

    char mover = ai_turn ? symbol : opponent.get_symbol();
    std::vector<bgf::Move<char>> moves = board.get_valid_moves(mover);
    if (moves.empty()) return 0;                                


    if (depth_left == 0) return evaluate(board, opponent.get_symbol());

    order_moves(moves);

    if (ai_turn) {                                  // MAX node
        int best = -INF;
        for (const auto& m : moves) {
            board.update_board(m);
            best = std::max(best, search(board, opponent, depth_left - 1, ply + 1,
                                         alpha, beta, false));
            board.undo_move(m);
            alpha = std::max(alpha, best);
            if (alpha >= beta) break;               // beta cut-off
        }
        return best;
    } else {                                        // MIN node
        int best = INF;
        for (const auto& m : moves) {
            board.update_board(m);
            best = std::min(best, search(board, opponent, depth_left - 1, ply + 1,
                                         alpha, beta, true));
            board.undo_move(m);
            beta = std::min(beta, best);
            if (alpha >= beta) break;               // alpha cut-off
        }
        return best;
    }
}

int DiamondSmartPlayer::evaluate(const bgf::Board<char>& board, char opp_symbol) const {
    const char me = symbol;
    int score = 0;


    char center = board.get_cell(DiamondBoard::CENTER, DiamondBoard::CENTER);
    if (center == me)              score += CENTER_BONUS;
    else if (center == opp_symbol) score -= CENTER_BONUS;



    int fork_me[DiamondBoard::SIZE][DiamondBoard::SIZE] = {};
    int fork_op[DiamondBoard::SIZE][DiamondBoard::SIZE] = {};


    for (const DiamondLine& line : DiamondBoard::lines()) {
        int mine = 0, theirs = 0;
        for (int k = 0; k < line.len; ++k) {
            char v = board.get_cell(line.r[k], line.c[k]);
            if (v == me) ++mine;
            else if (v == opp_symbol) ++theirs;
        }

        if (theirs == 0 && mine > 0) {              // window still open for me
            score += (line.len == 3) ? W3[mine] : W4[mine];
            if (mine >= 2)
                for (int k = 0; k < line.len; ++k)
                    if (board.get_cell(line.r[k], line.c[k]) == DiamondBoard::BLANK)
                        fork_me[line.r[k]][line.c[k]] |= (1 << line.dir);
        } else if (mine == 0 && theirs > 0) {       // window still open for the enemy
            score -= (line.len == 3) ? W3[theirs] : W4[theirs];
            if (theirs >= 2)
                for (int k = 0; k < line.len; ++k)
                    if (board.get_cell(line.r[k], line.c[k]) == DiamondBoard::BLANK)
                        fork_op[line.r[k]][line.c[k]] |= (1 << line.dir);
        }
    }


    for (int r = 0; r < DiamondBoard::SIZE; ++r)
        for (int c = 0; c < DiamondBoard::SIZE; ++c) {
            if (count_bits(fork_me[r][c]) >= 2) score += FORK_BONUS;
            if (count_bits(fork_op[r][c]) >= 2) score -= FORK_BONUS;
        }

    return score;
}



DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(5) {}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    const int n = static_cast<int>(matrix.size());

    std::cout << "\n    ";                           
    for (int c = 0; c < n; ++c)
        std::cout << "  " << c << "   ";
    std::cout << "\n";

    for (int r = 0; r < n; ++r) {
        std::cout << " " << r << "  ";              
        for (int c = 0; c < n; ++c) {
            char v = matrix[r][c];
            if (v == DiamondBoard::INVALID)
                std::cout << "      ";               
            else if (v == DiamondBoard::BLANK)
                std::cout << "[" << r << "," << c << "] ";   
            else
                std::cout << "[ " << v << " ] ";            
        }
        std::cout << "\n";
    }
    std::cout << "\n  [r,c] = free cell (type: row column)\n" << std::endl;
}

std::shared_ptr<bgf::Player<char>> DiamondConsoleUI::create_player(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondSmartPlayer>(name, symbol);
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    std::cout << "=== Diamond Tic-Tac-Toe ===\n"
              << "Win: make a line of 3 AND a line of 4 in different directions.\n\n";

    std::string name1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    return { create_player(name1, 'X', type1), create_player(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row = 0, col = 0;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter row and column of a free cell: ";

    if (!(std::cin >> row >> col)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}
