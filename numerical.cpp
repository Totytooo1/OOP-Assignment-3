#include "numerical.h"
#include <algorithm>
#include <iostream>
#include <limits>
using namespace bgf;

NumericalBoard::NumericalBoard() : Board<int>(3, 3, BLANK) {}      //3*3 board 

bool NumericalBoard::update_board(const Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int n = move.get_symbol();

    if (!in_bounds(x, y)) return false;             
    if (n < 1 || n > 9) return false;               //my range{1,2,.....,8,9}
    if (board[x][y] != BLANK) return false;         //board already filled
    if (used[n]) return false;                     //num already used

    // الحركات الزوجية (0,2,4..) = اللاعب الأول = أرقام فردية
    bool odd_turn = (n_moves % 2 == 0);
    if ((n % 2 == 1) != odd_turn) return false;

    board[x][y] = n;
    used[n] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    used[board[x][y]] = false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalBoard::is_win(const Player<int>&) const {
   for (int i = 0; i < 3; ++i) {

        if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0 &&    //check rows
            (board[i][0] + board[i][1] + board[i][2] == 15)) {
            return true;
        }
        if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0 &&    //check columns
            (board[0][i] + board[1][i] + board[2][i] == 15)) {
            return true;
        }
    }

    if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0 &&       //check diagonal 1
        (board[0][0] + board[1][1] + board[2][2] == 15)) {
        return true;
    }

    if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0 &&        //check diagonal 2
        (board[0][2] + board[1][1] + board[2][0] == 15)) {
        return true;
    }

    return false;
}

bool NumericalBoard::is_draw(const Player<int>& player) const {
    return n_moves == 9 && !is_win(player);                         //board full(9) and no winner
}

std::unique_ptr<Board<int>> NumericalBoard::clone() const { 
    return std::make_unique<NumericalBoard>(*this);    
}

std::vector<Move<int>> NumericalBoard::get_valid_moves(int symbol) const { //select all avilable moves(ai, random)
    std::vector<Move<int>> moves;

    int start;
    if (symbol % 2 == 0) {start = 2;}                               //start even or odd
    else {start = 1;}
    for (int n = start; n <= 9; n += 2) {
        if (used[n]) continue;                                      // check from arr (used or not)
        for (int i = 0; i < 3; ++i)                                         //check board
            for (int j = 0; j < 3; ++j)
                if (board[i][j] == BLANK)
                    moves.emplace_back(i, j, n);       // valid moves (R,C,N)
    }
    return moves;
}

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {}
std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI) {
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        }

        return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
    };

     return {
        create_player("Player 1 (Odd numbers: 1, 3, 5, 7, 9)", 1),
        create_player("Player 2 (Even numbers: 2, 4, 6, 8)", 2)
    };
}
std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(
    const bgf::Player<int>& player) {
    int x, y, num;
    std::string type_msg;
    if (player.get_symbol() % 2 != 0) {
        type_msg = "Odd: 1, 3, 5, 7, 9";
    } else {
        type_msg = "Even: 2, 4, 6, 8";
    }

    std::cout << "\n" << player.get_name() << " (" << type_msg << "), enter row (0-2), col (0-2), and number: ";

    while (!(std::cin >> x >> y >> num) || x < 0 || x > 2 || y < 0 || y > 2 || num < 1 || num > 9) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input! Enter row (0-2), col (0-2), and number (1-9): ";
    }
    return bgf::Move<int>(x, y, num);
}