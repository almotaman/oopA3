#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>


struct DiamondLine {
    int dir;     
    int len;     
    int r[4];    
    int c[4];    
};


class DiamondBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';      
    static constexpr char INVALID = '#';    
    static constexpr int SIZE = 5;
    static constexpr int CENTER = 2;
    static constexpr int PLAYABLE_CELLS = 13;

    DiamondBoard();


    static bool is_playable_cell(int r, int c);

    static const std::vector<DiamondLine>& lines();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondSmartPlayer : public bgf::Player<char> {
public:
    DiamondSmartPlayer(std::string name, char symbol, int max_depth = 6);

    std::optional<bgf::Move<char>> choose_move() override;

private:
    int max_depth_;

    int search(bgf::Board<char>& board,
               const bgf::Player<char>& opponent,
               int depth_left, int ply,
               int alpha, int beta,
               bool ai_turn) const;


    int evaluate(const bgf::Board<char>& board, char opp_symbol) const;

    char opponent_symbol() const;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& name,
                                                     char symbol,
                                                     bgf::PlayerType type) const;
};
