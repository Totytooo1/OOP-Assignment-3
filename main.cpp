#include "BoardGame_Framework.h"
#include "Game13.h"
#include "Game3.h"
#include "Game4.h"
#include "Game8.h"
#include <limits>
#include <iostream>

void play_Game13() {
    auto ui = std::make_shared<Game13ConsoleUI>();
    auto board = std::make_shared<Game13Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game3() {
    auto ui = std::make_shared<Game3ConsoleUI>();
    auto board = std::make_shared<Game3Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game4() {
    auto ui = std::make_shared<Game4ConsoleUI>();
    auto board = std::make_shared<Game4Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game8() {
    auto ui = std::make_shared<Game8ConsoleUI>();
    auto board = std::make_shared<Game8Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Game 13: Memory Tic-Tac-Toe\n"
            << "2. Game 3: 5 x 5 Tic Tac Toe\n"
            << "3. Game 4: Word Tic-tac-toe\n"
            << "4. Game 8: Pyramid Tic-Tac-Toe\n"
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
        case 4:
            play_Game8();
            break;
        case 3:
            play_Game4();
            break;
        case 2:
            play_Game3();
            break;
        case 1:
            play_Game13();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
