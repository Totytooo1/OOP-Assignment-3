#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
public:
    static constexpr int SIZE = 7;
    static bool in_diamond(int r, int c) {
        static const char* shape[SIZE] = {
            "###.###",
            "##...##",
            "#.....#",
            ".......",
            "#.....#",
            "##...##",
            "###.###"
        };
        return shape[r][c] == '.';
    }

private:
    static constexpr char BLANK = '.';   // valid
    int valid_cells = 0;                 // diamond
public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 4;   

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing,
                int alpha, int beta) const;

public:
    DiamondMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
