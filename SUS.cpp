#include "SUS.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SUSBoard ==================== //

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus_at(int x, int y) const {//counts SUS at current move of(x,y) 
    int playerPoints = 0;
    if (board[x][0] == 'S' && board[x][1] == 'U' && board[x][2] == 'S') {//check the row elements
        playerPoints++;
    }
    if (board[0][y] == 'S' && board[1][y] == 'U' && board[2][y] == 'S') {//check the column elements
        playerPoints++;
    }
    if (x == y) {//check the main diagonal elements
        if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') {
            playerPoints++;
        }
    }
    if (x + y == 2) {//check the sub diagonal elements
        if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') {
            playerPoints++;
        }
    }
    return playerPoints;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    int CurrentSUSpoints = count_sus_at(x, y);
    if (sym=='S') {
        sPlayerScore += CurrentSUSpoints;
    }
    else if(sym=='U') {
        uPlayerScore += CurrentSUSpoints;
    }
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    if (n_moves<9) {
        return false;
    }
    if (sym=='S') {
        return sPlayerScore > uPlayerScore;
    }
    if (sym == 'U') {
        return uPlayerScore > sPlayerScore;
    }
    return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

// ==================== SUSConsoleUI ==================== //

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
