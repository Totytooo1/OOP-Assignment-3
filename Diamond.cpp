#include "Diamond.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
using namespace std;
using namespace bgf;

DiamondBoard::DiamondBoard() : Board<char>(7, 7, BLANK) {
    for (int i = 0; i < 7; ++i)
        for (int j = 0; j < 7; ++j)
            if (in_diamond(i, j))                               //board 7*7, (calculate diamond)
                ++valid_cells;                                  //count valid (diamond) 
}

bool DiamondBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)||!in_diamond(x, y)) return false;
    if (board[x][y] != BLANK) return false;  
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::is_win(const Player<char>& player) const {
    char s = player.get_symbol();
    struct Line {
        int dir;                                                                    //dirction
        vector<pair<int, int>> cells;
    };
    static const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };          //4 dirctions
    vector<Line> threes, fours;

    for (int len = 3; len <= 4; ++len) {
        for (int r = 0; r < SIZE; ++r) {
            for (int c = 0; c < SIZE; ++c) {
                for (int d = 0; d < 4; ++d) {
                    vector<pair<int, int>> cells;
                    bool ok = true;
                    for (int k = 0; k < len; ++k) {
                        int rr = r + dirs[d][0] * k;
                        int cc = c + dirs[d][1] * k;
                        if (!in_bounds(rr, cc) || board[rr][cc] != s) { ok = false; break; }
                        cells.emplace_back(rr, cc);
                    }
                    if (ok) {
                        if (len == 3) threes.push_back({ d, cells });
                        else          fours.push_back({ d, cells });
                    }
                }
            }
        }
    }

    for (const auto& a : threes) {                                                        //every 3 ,,4
        for (const auto& b : fours) {
            if (a.dir == b.dir) continue;   // diff directions

            int shared = 0;
            for (const auto& ca : a.cells)
                for (const auto& cb : b.cells)
                    if (ca == cb) ++shared;

            if (shared <= 1) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const Player<char>& player) const {
    return n_moves == valid_cells && !is_win(player);
}

unique_ptr<Board<char>> DiamondBoard::clone() const {
    return make_unique<DiamondBoard>(*this);
}

vector<Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < SIZE; ++i)
        for (int j = 0; j < SIZE; ++j)
            if (in_diamond(i, j) && board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

//MinimaxPlayer

DiamondMinimaxPlayer::DiamondMinimaxPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing,
                                  int alpha, int beta) const {
    if (depth >= MAX_DEPTH) return 0;   // وصلنا لأقصى عمق: نعتبرها متعادلة

    char sym = is_maximizing ? symbol : opponent_symbol();
    Player<char> mover("sim", sym, PlayerType::HUMAN);  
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
    return best;
}

optional<Move<char>> DiamondMinimaxPlayer::choose_move() {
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

DiamondConsoleUI::DiamondConsoleUI() : ConsoleUI<char>(3) {}
void DiamondConsoleUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    int n = static_cast<int>(matrix.size());

    cout << "\n   ";
    for (int j = 0; j < n; ++j)                         //from 0->6 columns
        cout << " " << j << " ";                        //column numbers
    cout << "\n";

    for (int i = 0; i < n; ++i) {
        cout << setw(2) << i << " ";
        for (int j = 0; j < n; ++j) {
            if (DiamondBoard::in_diamond(i, j))
                cout << "[" << matrix[i][j] << "]";
            else
                cout << " # ";
        }
        cout << "\n";
    }
    cout << endl;
}

array<shared_ptr<Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto make = [&](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        if (type == PlayerType::RANDOM)
            return make_shared<RandomPlayer<char>>(name, symbol);
        if (type == PlayerType::AI)
            return make_shared<DiamondMinimaxPlayer>(name, symbol);
        return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
    };

    display_message("Diamond Tic-Tac-Toe: make a line of 3 AND a line of 4 (different directions) to win!");
    auto p1 = make("Player 1 (X)", 'X');
    auto p2 = make("Player 2 (O)", 'O');
    return { p1, p2 };
}

optional<Move<char>> DiamondConsoleUI::get_human_move(const Player<char>& player) {
    cout << player.get_name() << " (" << player.get_symbol()
         << ") - enter row col: ";

    int r, c;
    if (!(cin >> r >> c)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(r, c, player.get_symbol());
}
