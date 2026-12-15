#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <utility>

// ==================== FourInRowBoard ====================

class FourInRowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::pair<int, int> lastMove = { -1, -1 };

public:
    FourInRowBoard();

    int get_available_row(int column) const;
    bool check_four_in_row(int x, int y, char symbol) const;
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ==================== FourInRowConsoleUI ====================

class FourInRowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInRowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player
    ) override;
};
