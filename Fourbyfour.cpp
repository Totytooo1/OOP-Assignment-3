#include "FourByFour.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace std;
using namespace bgf;

FourByFourBoard::FourByFourBoard() : Board<char>(4, 4, BLANK) {
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };                                      //show x o x o
}

bool FourByFourBoard::update_board(const Move<char>& move) {
    if (!move.has_origin()) return false;                           //move piece

    int to_x = move.get_x();
    int to_y = move.get_y();
    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    char s = move.get_symbol();

    if (!in_bounds(to_x, to_y) || !in_bounds(from_x, from_y)) return false;
    if (board[from_x][from_y] != s) return false;                                      // piece is not for u
    if (board[to_x][to_y] != BLANK) return false;                                      // not avilable

    int dist = abs(to_x - from_x) + abs(to_y - from_y);                                 // 1 step (vir,,hor)
    if (dist != 1) return false;

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = s;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const Move<char>& move) {
    if (!move.has_origin()) return false;

    int to_x = move.get_x();
    int to_y = move.get_y();
    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();

    if (!in_bounds(to_x, to_y) || !in_bounds(from_x, from_y)) return false;
    if (board[to_x][to_y] != move.get_symbol() || board[from_x][from_y] != BLANK) return false;

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = move.get_symbol();
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const Player<char>& player) const {
    char s = player.get_symbol();

    for (int r = 0; r < 4; ++r)                                                                                 //check rows
        for (int c = 0; c <= 1; ++c)
            if (board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s)
                return true;

    for (int c = 0; c < 4; ++c)                                                                                 //check columns
        for (int r = 0; r <= 1; ++r)
            if (board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s)
                return true;

    for (int r = 0; r <= 1; ++r)                                                                            //check diagonals
        for (int c = 0; c <= 1; ++c)
            if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s)
                return true;

    for (int r = 0; r <= 1; ++r)
        for (int c = 2; c <= 3; ++c)
            if (board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s)
                return true;

    return false;
}

bool FourByFourBoard::is_draw(const Player<char>& player) const {
    if (is_win(player)) return false;

    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return n_moves >= MAX_MOVES || get_valid_moves(opp).empty();                    //next player has no moves or max moves reached
}

unique_ptr<Board<char>> FourByFourBoard::clone() const {
    return make_unique<FourByFourBoard>(*this);
}
vector<Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    static const int dirs[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };

    vector<Move<char>> moves;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (board[i][j] != symbol) continue;
            for (int d = 0; d < 4; ++d) {
                int ni = i + dirs[d][0];
                int nj = j + dirs[d][1];
                if (in_bounds(ni, nj) && board[ni][nj] == BLANK)
                    moves.emplace_back(ni, nj, symbol, i, j);   
            }
        }
    }
    return moves;
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FourByFourMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing,
                                     int alpha, int beta) const {
    if (depth >= MAX_DEPTH) return 0;   

    char sym = is_maximizing ? symbol : opponent_symbol();
    Player<char> mover("sim", sym, PlayerType::HUMAN);   //temporary player 

    int best = is_maximizing ? -1000 : 1000;

    for (const auto& m : sim_board.get_valid_moves(sym)) {
        sim_board.update_board(m);

        int score;
        if (sim_board.is_win(mover))
            score = is_maximizing ? (100 - depth) : -(100 - depth);
        else if (sim_board.is_draw(mover))
            score = 0;
        else
            score = minimax(sim_board, depth + 1, !is_maximizing, alpha, beta);

        sim_board.undo_move(m);

        if (is_maximizing) { best = max(best, score); alpha = max(alpha, best); }
        else               { best = min(best, score); beta  = min(beta, best); }
        if (beta <= alpha) break;
    }
    return (best == 1000 || best == -1000) ? 0 : best;
}

optional<Move<char>> FourByFourMinimaxPlayer::choose_move() {
    if (!boardPtr) return nullopt;

    auto sim = boardPtr->clone();
    optional<Move<char>> best_move;
    int best = -1000;

    for (const auto& m : sim->get_valid_moves(symbol)) {
        sim->update_board(m);

        int score;
        if (sim->is_win(*this))        score = 100;
        else if (sim->is_draw(*this))  score = 0;
        else score = minimax(*sim, 1, false, -1000, 1000);

        sim->undo_move(m);

        if (score > best) { best = score; best_move = m; }
    }
    return best_move;
}

FourByFourConsoleUI::FourByFourConsoleUI() : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto make = [&](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        if (type == PlayerType::RANDOM)
            return make_shared<RandomPlayer<char>>(name, symbol);
        if (type == PlayerType::AI)
            return make_shared<FourByFourMinimaxPlayer>(name, symbol);
        return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
    };

    display_message("4x4 Tic-Tac-Toe: move one of your tokens 1 step (up/down/left/right) into an empty cell.");
    display_message("Get 3 tokens in a row, column or diagonal to win!");
    auto p1 = make("Player 1 (X)", 'X');
    auto p2 = make("Player 2 (O)", 'O');
    return { p1, p2 };
}

optional<Move<char>> FourByFourConsoleUI::get_human_move(const Player<char>& player) {
    cout << player.get_name() << " (" << player.get_symbol()
         << ") - enter from_row from_col to_row to_col: ";

    int fr, fc, tr, tc;
    if (!(cin >> fr >> fc >> tr >> tc)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(tr, tc, player.get_symbol(), fr, fc);
}
