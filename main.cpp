#include "BoardGame_Framework.h"
#include "Game13.h"
#include "numerical.h"
#include "SUS.h"
#include "FourInRow.h"
#include <iostream>
#include <limits>

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_Game13() {
    auto ui = std::make_shared<Game13ConsoleUI>();
    auto board = std::make_shared<Game13Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_SUS() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_FourInRow() {
    auto ui = std::make_shared<FourInRowConsoleUI>();
    auto board = std::make_shared<FourInRowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Numerical Tic-Tac-Toe\n"
            << "2. Game 13: Memory Tic-Tac-Toe\n"
            << "3. Game 1: SUS Tic-Tac-Toe\n"
            << "4. Game 2: Four In a Row Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_numerical();
            break;
        case 2:
            play_Game13();
            break;
        case 3:
            play_SUS();
            break;
        case 4:
            play_FourInRow();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
