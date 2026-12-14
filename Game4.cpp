#include "Game4.h"
#include <fstream>
#include <iostream>
#include <limits>

// Board
Game4Board::Game4Board()
    // 3x3 board
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary();
}

// Loads all valid words from 'dic.txt'
void Game4Board::load_dictionary() {
    std::ifstream file("dic.txt");
    if (!file.is_open()) {
        std::cerr << "Error: Could not open 'dic.txt'.\n";
        return;
    }

    std::string word;
    while (file >> word) {
        dictionary.insert(word);
    }
}

// Checks all rows, columns, and diagonals to see if any 3 letter word was formed
bool Game4Board::has_winning_word() const {
    for (int i = 0; i < 3; ++i) {
        // Horizontal (-)
        std::string row = { board[i][0], board[i][1], board[i][2] };
        // Vertical (|)
        std::string col = { board[0][i], board[1][i], board[2][i] };

        if (dictionary.count(row) || dictionary.count(col)) {
            return true;
        }
    }

    // Diagonal (\) and Anti-Diagonal (/)
    std::string diag1 = { board[0][0], board[1][1], board[2][2] };
    std::string diag2 = { board[0][2], board[1][1], board[2][0] };

    return dictionary.count(diag1) || dictionary.count(diag2);
}

bool Game4Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    // Reject out of bounds moves, occupied cells, or characters outside A-Z
    if (!in_bounds(x, y) || board[x][y] != BLANK || letter < 'A' || letter > 'Z') {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool Game4Board::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return has_winning_word();
}

bool Game4Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> Game4Board::clone() const {
    return std::make_unique<Game4Board>(*this);
}

// Generate every empty cell, letter A-Z
std::vector<bgf::Move<char>> Game4Board::get_valid_moves(char symbol) const {
    (void)symbol;

    std::vector<bgf::Move<char>> valid_moves;
    
    valid_moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i) {
        
        for (int j = 0; j < columns; ++j) {
            
            if (board[i][j] == BLANK) {
                
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    
                    valid_moves.emplace_back(i, j, ch);
                }
            }
        }
    }
    return valid_moves;
}

// Console UI
Game4ConsoleUI::Game4ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Game4ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::AI:
            return std::make_shared<Game4AIPlayer>(name, symbol);
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}

std::optional<bgf::Move<char>> Game4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
        << ", enter x, y (0 to 2) and an uppercase letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
           letter < 'A' || letter > 'Z') {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and an uppercase letter (A-Z): ";
    }

    return bgf::Move<char>(x, y, letter);
}

// AI Player
bool Game4Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

Game4AIPlayer::Game4AIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Returns true if the opponent can complete a 3-letter word on their very next turn
bool Game4AIPlayer::has_immediate_win(Game4Board& sim_board) const {
    if (sim_board.n_moves < 2) return false;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (sim_board.board[r][c] == Game4Board::BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    bgf::Move<char> m(r, c, ch);
                    sim_board.update_board(m);
                    bool win = sim_board.has_winning_word();
                    sim_board.undo_move(m);

                    if (win) return true;
                }
            }
        }
    }
    return false;
}

std::optional<bgf::Move<char>> Game4AIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    auto cloned = board->clone();
    auto* sim_board = dynamic_cast<Game4Board*>(cloned.get());
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    const std::string common_letters = "AEIOUSTRNLCDPM";
    bgf::Move<char> best_move = candidates[0];
    int best_score = -1;

    for (const auto& move : candidates) {
        sim_board->update_board(move);

        // Take an immediate winning word if available
        if (sim_board->has_winning_word()) {
            sim_board->undo_move(move);
            return move;
        }

        // Check if this move leaves the opponent with a 1 move win
        bool safe = !has_immediate_win(*sim_board);
        sim_board->undo_move(move);

        // Score safe moves higher, favoring the center cell and common letters
        int score = safe ? 10 : 0;
        if (move.get_x() == 1 && move.get_y() == 1) score += 2;
        if (common_letters.find(move.get_symbol()) != std::string::npos) score += 1;

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}