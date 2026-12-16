#pragma once
#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>


class MisereBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';

    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;


    bool is_win(const bgf::Player<char>& player) const override;

    bool is_lose(const bgf::Player<char>& player) const override;

    bool is_draw(const bgf::Player<char>& player) const override;


    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

private:

    bool has_three_in_row(char symbol) const;

    bool any_three_in_row() const;
};

// 

// 
class MisereSmartPlayer : public bgf::Player<char> {
public:
    MisereSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;

private:
    
    
    int minimax(bgf::Board<char>& board,
                const bgf::Player<char>& opponent,
                int depth,
                bool ai_turn) const;

    char opponent_symbol() const;
};

 
 
class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& name,
                                                     char symbol,
                                                     bgf::PlayerType type) const;
};
