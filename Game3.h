#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class Game3AIPlayer;

class Game3Board : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int count_three_in_a_row(char s) const;

    friend class Game3AIPlayer;

public:
    Game3Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class Game3AIPlayer : public bgf::Player<char> {
private:
    int max_depth;

    char opponent_symbol() const;
    int evaluate(const Game3Board& sim_board) const;
    int minimax(Game3Board& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    Game3AIPlayer(std::string name, char symbol, int max_depth = 3);

    std::optional<bgf::Move<char>> choose_move() override;
};

class Game3ConsoleUI : public bgf::ConsoleUI<char> {
public:
    Game3ConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};