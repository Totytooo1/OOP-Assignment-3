#include "FourInRow.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FourInRowBoard ==================== //

FourInRowBoard::FourInRowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

int FourInRowBoard::get_available_row(int column) const {//takes column as an input and return the valid row 
    for (int row = 5; row>= 0;row--) {
        if (board[row][column]== BLANK) {
            return row;
        }
    }
    return -1;
}

bool FourInRowBoard::check_four_in_row(int x, int y, char symbol) const {
    int counter = 1;//starts from 1 to take the current symbol
    for (int rightColumns = y+1; rightColumns <7; rightColumns++) {//check the right direction of the current row
        if (board[x][rightColumns] == symbol) {
            counter++;
        }
        else break;
    }
    for (int leftColumns = y - 1; leftColumns >=0; leftColumns--) {//check the left direction of the current row
        if (board[x][leftColumns] == symbol) {
            counter++;
        }
        else break;
    }
    if (counter>=4) {
        return true;
    }
    counter = 1;
    for (int upperRows = x - 1; upperRows >= 0; upperRows--) {//check the upper direction of the current column
        if (board[upperRows][y] == symbol) {
            counter++;
        }
        else break;
    }
    for (int lowerRows = x + 1; lowerRows < 6; lowerRows++) {//check the lower direction of the current column
        if (board[lowerRows][y] == symbol) {
            counter++;
        }
        else break;
    }
    if (counter >= 4) {
        return true;
    }
    counter = 1;
    for (int i = 1; x - i >=0 && y + i< 7; i++) {//check the upper main diagonal direction 
        if (board[x-i][y+i] == symbol) {
            counter++;
        }
        else break;
    }
    for (int i = 1; x + i <6 && y - i >=0; i++) {//check the lower main diagonal direction 
        if (board[x + i][y - i] == symbol) {
            counter++;
        }
        else break;
    }
    if (counter >= 4) {
        return true;
    }
    counter = 1;
    for (int i = 1; x - i >=0 && y - i >=0; i++) {//check the upper another diagonal direction 
        if (board[x - i][y - i] == symbol) {
            counter++;
        }
        else break;
    }
    for (int i = 1; x + i <6 && y + i < 7; i++) {//check the lower another diagonal direction 
        if (board[x + i][y + i] == symbol) {
            counter++;
        }
        else break;
    }
    if (counter >= 4) {
        return true;
    }
    return false;
}

bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int y = move.get_y();
    char sym = move.get_symbol();
    if (y<0 || y>6) {
        return false;
    }

    int row = get_available_row(y);

    if (row == -1 || !in_bounds(row, y)) {
        return false;
    }

    board[row][y] = sym;
    lastMove = { row, y };//pair of the last move
    ++n_moves;
    
    return true;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    if (lastMove.first == -1) {
        return false;
    }
    if (lastMove.second == -1) {
        return false;
    }
    return check_four_in_row(lastMove.first, lastMove.second, player.get_symbol());
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

std::vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {//used in random player
    std::vector<bgf::Move<char>> moves;

    for (int column = 0; column < 7; ++column) {
        int availableRow = get_available_row(column);

        if (availableRow != -1) {
            moves.emplace_back(availableRow, column, symbol);
        }
    }

    return moves;
}

// ==================== FourInRowConsoleUI ==================== //

FourInRowConsoleUI::FourInRowConsoleUI()
    : bgf::ConsoleUI<char>(4) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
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
        create_player("Player x", 'x'),
        create_player("Player o", 'o')
    };
}

std::optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(
    const bgf::Player<char>& player) {

    int y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(std::cin >> y) || y < 0 || y > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a column between 0 and 6: ";
    }

    return bgf::Move<char>(0, y, player.get_symbol());
}


