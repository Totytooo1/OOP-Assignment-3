#include "Game3.h"
#include <algorithm>
#include <iostream>
#include <limits>

// Board
Game3Board::Game3Board()
    // 5x5 board
    : bgf::Board<char>(5, 5, BLANK) {
}

bool Game3Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

// This Function loops around to find if there is any vaild 3 in a row 
// whether they are (Horizontal,Vertical,Diagonal,Anti-Diagonal)
int Game3Board::count_three_in_a_row(char s) const {
    int count = 0;

    // Horizontal (-)
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c <= 2; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s) {
                ++count;
            }
        }
    }

    // Vertical (|)
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s) {
                ++count;
            }
        }
    }

    // Diagonal (\)
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 2; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) {
                ++count;
            }
        }
    }

    // Anti-Diagonal (/)
    for (int r = 0; r <= 2; ++r) {
        for (int c = 2; c < 5; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s) {
                ++count;
            }
        }
    }

    return count;
}

bool Game3Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char s = player.get_symbol();
    char opp;
    if (s == 'X') {
        opp = 'O';
    } else {
        opp = 'X';
    }
    return count_three_in_a_row(s) > count_three_in_a_row(opp);
}

bool Game3Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char s = player.get_symbol();
    char opp;
    if (s == 'X') {
        opp = 'O';
    } else {
        opp = 'X';
    }
    return count_three_in_a_row(opp) > count_three_in_a_row(s);
}

bool Game3Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char s = player.get_symbol();
    char opp;
    if (s == 'X') {
        opp = 'O';
    } else {
        opp = 'X';
    }
    return count_three_in_a_row(s) == count_three_in_a_row(opp);
}

std::vector<bgf::Move<char>> Game3Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                valid_moves.emplace_back(i, j, symbol);
            }
        }
    }
    return valid_moves;
}

bool Game3Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> Game3Board::clone() const {
    return std::make_unique<Game3Board>(*this);
}

// Console User Interface
Game3ConsoleUI::Game3ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Game3ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::AI:
            return std::make_shared<Game3AIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> Game3ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// AI player

Game3AIPlayer::Game3AIPlayer(std::string name, char symbol, int max_depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI), max_depth(max_depth) {
}

char Game3AIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int Game3AIPlayer::evaluate(const Game3Board& sim_board) const {
    char ai = this->symbol;
    char opp = opponent_symbol();

    int ai_lines = sim_board.count_three_in_a_row(ai);
    int opp_lines = sim_board.count_three_in_a_row(opp);

    if (sim_board.n_moves >= 24) {
        return (ai_lines - opp_lines) * 1000;
    }

    int score = (ai_lines - opp_lines) * 100;

    auto score_window = [&](char c1, char c2, char c3) {
        int ai_cnt = (c1 == ai) + (c2 == ai) + (c3 == ai);
        int opp_cnt = (c1 == opp) + (c2 == opp) + (c3 == opp);
        int blank_cnt = (c1 == Game3Board::BLANK) + (c2 == Game3Board::BLANK) + (c3 == Game3Board::BLANK);

        if (ai_cnt == 2 && blank_cnt == 1) score += 10;
        else if (opp_cnt == 2 && blank_cnt == 1) score -= 12;
    };

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c <= 2; ++c) {
            score_window(sim_board.board[r][c], sim_board.board[r][c + 1], sim_board.board[r][c + 2]);
        }
    }
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c < 5; ++c) {
            score_window(sim_board.board[r][c], sim_board.board[r + 1][c], sim_board.board[r + 2][c]);
        }
    }
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 2; ++c) {
            score_window(sim_board.board[r][c], sim_board.board[r + 1][c + 1], sim_board.board[r + 2][c + 2]);
        }
    }
    for (int r = 0; r <= 2; ++r) {
        for (int c = 2; c < 5; ++c) {
            score_window(sim_board.board[r][c], sim_board.board[r + 1][c - 1], sim_board.board[r + 2][c - 2]);
        }
    }

    if (sim_board.board[2][2] == ai) score += 4;
    else if (sim_board.board[2][2] == opp) score -= 4;

    return score;
}

int Game3AIPlayer::minimax(Game3Board& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (depth == 0 || sim_board.n_moves >= 24) {
        return evaluate(sim_board);
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth - 1, alpha, beta, false));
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
            best_score = std::min(best_score, minimax(sim_board, depth - 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> Game3AIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<Game3Board*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    int search_depth = (sim_board->n_moves >= 14) ? 5 : max_depth;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, search_depth - 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}