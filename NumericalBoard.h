#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <unordered_set>

class NumericalBoard : public bgf::Board<int> {
private:
	std::unordered_set<int> used_numbers;

	bool is_valid_parity(int num) const {
		const bool expect_odd = (n_moves % 2 == 0);
		return expect_odd ? (num >= 1 && num <= 9 && num % 2 == 1)
						  : (num >= 2 && num <= 8 && num % 2 == 0);
	}

	bool has_line_of_15() const {
		for (int i = 0; i < 3; ++i) {
			if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0 &&
				board[i][0] + board[i][1] + board[i][2] == 15) {
				return true;
			}
			if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0 &&
				board[0][i] + board[1][i] + board[2][i] == 15) {
				return true;
			}
		}

		if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0 &&
			board[0][0] + board[1][1] + board[2][2] == 15) {
			return true;
		}
		return board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0 &&
			   board[0][2] + board[1][1] + board[2][0] == 15;
	}

public:
	NumericalBoard() : bgf::Board<int>(3, 3) {
		board.assign(3, std::vector<int>(3, 0));
	}

	bool update_board(const bgf::Move<int>& move) override {
		const int r = move.get_x();
		const int c = move.get_y();
		const int val = move.get_symbol();

		if (r < 0 || r >= 3 || c < 0 || c >= 3 || board[r][c] != 0 ||
			!is_valid_parity(val) || used_numbers.count(val) != 0) {
			return false;
		}

		board[r][c] = val;
		used_numbers.insert(val);
		++n_moves;
		return true;
	}

	bool is_win(const bgf::Player<int>& player) const override {
		(void)player;
		return has_line_of_15();
	}

	bool is_draw(const bgf::Player<int>& player) const override {
		(void)player;
		return n_moves == 9 && !has_line_of_15();
	}

	std::vector<bgf::Move<int>> get_valid_moves(int /*unused_symbol*/) const override {
		std::vector<bgf::Move<int>> moves;
		const bool expect_odd = (n_moves % 2 == 0);
		const int start = expect_odd ? 1 : 2;
		const int end = expect_odd ? 9 : 8;

		for (int num = start; num <= end; num += 2) {
			if (used_numbers.count(num) == 0) {
				for (int r = 0; r < 3; ++r) {
					for (int c = 0; c < 3; ++c) {
						if (board[r][c] == 0) {
							moves.emplace_back(r, c, num);
						}
					}
				}
			}
		}
		return moves;
	}
};