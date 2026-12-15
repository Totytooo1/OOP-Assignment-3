#include "Game8.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

// Board
Game8Board::Game8Board()
    // 3 rows x 5 columns, corners outside the pyramid are #
    : bgf::Board<char>(3, 5, INVALID) {
    for (int r = 0; r < rows; ++r) {

        for (int c = 0; c < columns; ++c) {

            if (std::abs(c - 2) <= r) {

                board[r][c] = BLANK;
            }
        }
    }
}

// Checks whether (x, y) lies inside the pyramid
bool Game8Board::is_pyramid_cell(int x, int y) const {
    return in_bounds(x, y) && std::abs(y - 2) <= x;
}

// Checks all 7 possible 3 in a row lines (horizontal, vertical, diagonal, anti-diagonal)
bool Game8Board::has_three_in_a_row(char s) const {
    // Vertical (|)
    if (board[0][2] == s && board[1][2] == s && board[2][2] == s) return true;

    
    // Horizontal (-)
    if (board[1][1] == s && board[1][2] == s && board[1][3] == s) return true;
    for (int c = 0; c <= 2; ++c) {
        if (board[2][c] == s && board[2][c + 1] == s && board[2][c + 2] == s) {
            return true;
        }
    }

    // Diagonal (\)
    if (board[0][2] == s && board[1][3] == s && board[2][4] == s) return true;

    // Anti-Diagonal (/)
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;

    return false;
}

bool Game8Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Reject cells outside the pyramid or already occupied
    if (!is_pyramid_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool Game8Board::is_win(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool Game8Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> Game8Board::clone() const {
    return std::make_unique<Game8Board>(*this);
}

std::vector<bgf::Move<char>> Game8Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;
    valid_moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        
        for (int j = 0; j < columns; ++j) {
            
            if (board[i][j] == BLANK) {
                valid_moves.emplace_back(i, j, symbol);
            }
        }
    }
    return valid_moves;
}

// Console UI
Game8ConsoleUI::Game8ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Game8ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        
        std::string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::AI:
            return std::make_shared<Game8AIPlayer>(name, symbol);
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> Game8ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (row 0: col 2 | row 1: cols 1-3 | row 2: cols 0-4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4 || std::abs(y - 2) > x) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid pyramid square. Enter valid x and y: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// AI Player
bool Game8Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_pyramid_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

Game8AIPlayer::Game8AIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char Game8AIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int Game8AIPlayer::minimax(Game8Board& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (sim_board.has_three_in_a_row(this->symbol)) return 10 - depth;
    if (sim_board.has_three_in_a_row(opponent_symbol())) return depth - 10;
    if (sim_board.n_moves == 9) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> Game8AIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    auto cloned = board->clone();
    auto* sim_board = dynamic_cast<Game8Board*>(cloned.get());
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}