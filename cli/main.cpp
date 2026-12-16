#include "BoardGame_Framework.h"
#include "SUS.h" //1
#include "FourInRow.h" //2
#include "Game3.h" //3
#include "Game4.h" //4
#include "Misere.h" //5
#include "Diamond.h" // 6
#include "Fourbyfour.h" //7
#include "Game8.h" //8
#include "numerical.h" //9
#include "Infinity_Game.h" //10
#include "Game13.h" //11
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

void play_SUS() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Infinity_Game() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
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

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_fourbyfour() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1.  SUS\n"
            << "2.  Four-in-a-row\n"
            << "3.  5 x 5 Tic Tac Toe\n"
            << "4.  Word Tic-tac-toe\n"
            << "5.  Misere Tic-Tac-Toe\n"
            << "6.  Diamond Tic-Tac-Toe\n"
            << "7.  4x4 Tic-Tac-Toe\n"
            << "8.  Pyramid Tic-Tac-Toe\n"
            << "9.  Numerical Tic-Tac-Toe\n"
            << "10. Infinity Tic-Tac-Toe\n"
            << "11. Memory Tic-Tac-Toe\n"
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
            play_SUS();
            break;
        case 2:
            play_FourInRow();
            break;
        case 3:
            play_Game3();
            break;
        case 4:
            play_Game4();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond();
            break;
        case 7:
            play_fourbyfour();
            break;
        case 8:
            play_Game8();
            break;
        case 9:
            play_numerical();
            break;
        case 10:
            play_Infinity_Game();
            break;
        case 11:
            play_Game13();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}