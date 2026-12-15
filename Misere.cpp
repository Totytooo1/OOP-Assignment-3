#include "Misere.h"
#include <algorithm>
#include <iostream>
#include <limits>
using namespace std;
using namespace bgf;

MisereBoard::MisereBoard() : Board<char>(3, 3, BLANK) {}    //board3*3


bool MisereBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)||board[x][y] != BLANK) return false;
    

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool MisereBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MisereBoard::is_win(const Player<char>&) const {                           // no winning condition
    return false;
}

bool MisereBoard::is_lose(const Player<char>& player) const {                   //when player has 3 in a row (lose)
    char s = player.get_symbol();                                               // char of player

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true; // if row
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true; // if column
        if(board[0][0] == s && board[1][1] == s && board[2][2] == s ||
           board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;  // if 2 diagonal
}
    return false;
}

bool MisereBoard::is_draw(const Player<char>& player) const {
    return n_moves == 9 && !is_lose(player);                            //filled board && not have loser = draw
}

unique_ptr<Board<char>> MisereBoard::clone() const {                   // copy from current board (ai,rand),,,(try)
    return make_unique<MisereBoard>(*this);
}

vector<Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;                                                  // vector of valid moves
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board[i][j] == BLANK)                                                       // if cell is empty
                moves.emplace_back(i, j, symbol);
    return moves;
}

MisereMinimaxPlayer::MisereMinimaxPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {}

char MisereMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int MisereMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    char sym = is_maximizing ? symbol : opponent_symbol();
    Player<char> mover("sim", sym, PlayerType::HUMAN);   

    int best = is_maximizing ? -100 : 100;

    for (const auto& m : sim_board.get_valid_moves(sym)) {
        sim_board.update_board(m);

        int score;
        if (sim_board.is_lose(mover))
           
            score = is_maximizing ? (-10 + depth) : (10 - depth);
        else if (sim_board.get_n_moves() == 9)
            score = 0;
        else
            score = minimax(sim_board, depth + 1, !is_maximizing);

        sim_board.undo_move(m);
        best = is_maximizing ? max(best, score) : min(best, score);
    }
    return best;
}

optional<Move<char>> MisereMinimaxPlayer::choose_move() {
    if (!boardPtr) return nullopt;

    auto sim = boardPtr->clone();
    optional<Move<char>> best_move;
    int best = -100;

    for (const auto& m : sim->get_valid_moves(symbol)) {
        sim->update_board(m);

        int score;
        if (sim->is_lose(*this))            score = -10;   
        else if (sim->get_n_moves() == 9)   score = 0;
        else score = minimax(*sim, 1, false);

        sim->undo_move(m);

        if (score > best) { best = score; best_move = m; }
    }
    return best_move;
}

MisereConsoleUI::MisereConsoleUI() : ConsoleUI<char>(3) {}                              //3cell width
array<shared_ptr<Player<char>>, 2> MisereConsoleUI::setup_players() {
    auto make = [&](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);                                           //player name
        PlayerType type = prompt_player_type(label);                                            //player type

        if (type == PlayerType::RANDOM)                                                 // random player (framework)
            return make_shared<RandomPlayer<char>>(name, symbol);
        if (type == PlayerType::AI)                                                     // ai player (minimax)
            return make_shared<MisereMinimaxPlayer>(name, symbol);
        return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);         // human player (get human move)
    };

    display_message("Misere Tic-Tac-Toe: whoever makes three in a row Loses"); 
    auto p1 = make("Player 1 (X)", 'X');                                            // make player 1 with symbol X
    auto p2 = make("Player 2 (O)", 'O');                                            // make player 2 with symbol O
    return { p1, p2 };                                                              // return array of players
}

optional<Move<char>> MisereConsoleUI::get_human_move(const Player<char>& player) {     // get human move from console
                                                                                                // if false return nullopt
    cout << player.get_name() << " (" << player.get_symbol()                               //print player name and symbol
              << ") - enter row col: ";

    int r, c;
    if (!(cin >> r >> c)) {
        cin.clear();                                                                  //if input is invalid, clear the error(cin work agin)
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;                                                                   // return nullopt if input is invalid
    }
    return Move<char>(r, c, player.get_symbol());
}
