# FCAI Board Games Collection (CS213 Assignment 3)

A collection of 11 board games (3 group games and 8 individual games) built in standard C++17 on top of 'BoardGame_Framework.h', integrated into a single native Win32 GUI ('main.cpp', 'GameSession.h') without third-party libraries.

See 'TEAM.txt' for team details and 'document part 2.pdf' for the full report, UML diagram, OOP analysis, peer code reviews, and demo video link.

## Build & Run (Windows / MinGW)

Compile all source files from the project root directory:

g++ -std=c++17 main.cpp SUS.cpp FourInRow.cpp Game3.cpp Game4.cpp Misere.cpp Diamond.cpp Fourbyfour.cpp Game8.cpp numerical.cpp Infinity_Game.cpp Game13.cpp -lgdi32 -mwindows -o BoardGamesWin32.exe


Run './BoardGamesWin32.exe' from the same directory as 'dic.txt' so **Word Tic-Tac-Toe** can load its dictionary.

---

## Group Games

### Game 13: Memory Tic-Tac-Toe
Memory Tic-Tac-Toe is a variation of traditional Tic-Tac-Toe played on a 3x3 board where players place their marks ('X' and 'O'), but each mark is hidden. Players must remember the positions of all previously placed marks.

The actual marks are kept internally while occupied cells appear hidden as '?' on the board. The game ends when a player aligns three of their marks horizontally, vertically, or diagonally. A draw occurs when all nine cells are occupied without a winner.

### Game 9: Numerical Tic-Tac-Toe
Numerical Tic-Tac-Toe is a mathematical variation of Tic-Tac-Toe played on a 3x3 board where players place numbers to form a line whose sum equals exactly 15.

Player 1 uses odd numbers ('1, 3, 5, 7, 9'), while Player 2 uses even numbers ('2, 4, 6, 8'). Players alternate turns, placing one unused number in an empty cell. Each number can only be used once. A player wins by completing a horizontal, vertical, or diagonal line of three numbers that add up to 15; if all cells are filled without one, the game ends in a draw.

### Game 11: Infinity Tic-Tac-Toe
Infinity Tic-Tac-Toe is played on a 3x3 board where the oldest marks are removed as the game goes on. Once six marks are on the board, each new move clears the oldest mark before placing the new one, leaving at most six marks on the board at any time (up to three per player). Because marks vanish, the game never ends in a draw—it ends only when a player aligns three of their marks in a row, column, or diagonal before those marks are removed.

---

## Individual Games

### Game 1: SUS
SUS is played on a 3x3 board. Player 1 uses 'S' and Player 2 uses 'U', keeping the same letter for the entire game. A player scores a point each time their move completes the sequence 'S-U-S' in a row, column, or diagonal. The game ends when the board is full, and the player with the highest score wins (a tie is a draw).

### Game 2: Four-in-a-row
Four-in-a-row is played on a 6x7 board (six rows and seven columns). A player chooses only a column, and the mark drops to the lowest empty cell in that column. The first player to align four marks horizontally, vertically, or diagonally wins. If all 42 cells are filled without a winner, the game is a draw.

### Game 3: 5x5 Tic-Tac-Toe
5x5 Tic-Tac-Toe is played on a 5x5 board. Players take turns placing 'X' and 'O' in empty cells until only one cell remains empty (24 moves total, 12 per player). The game does not stop at the first line; instead, each player's final score is the number of three-in-a-row sequences formed horizontally, vertically, or diagonally. The higher count wins, and equal counts draw.

### Game 4: Word Tic-Tac-Toe
Word Tic-Tac-Toe is played on a 3x3 board where each player places any letter from 'A' to 'Z' in an empty cell and can build on letters already placed. The first player to form a valid three-letter word in a row, column, or diagonal wins. Valid words are checked against 'dic.txt'. If the board fills with no valid word, the game is a draw.

### Game 5: Misère Tic-Tac-Toe
Misère Tic-Tac-Toe (Inverse Tic-Tac-Toe) is played on a standard 3x3 board with the goal reversed: a player who completes a line of three of their own marks (horizontally, vertically, or diagonally) loses the game. Players try to avoid forming a line while forcing the opponent to form one. If all 9 cells fill without any player losing, the game is a draw.

### Game 6: Diamond Tic-Tac-Toe
Diamond Tic-Tac-Toe is played on a diamond-shaped board of 25 playable cells inside a 7x7 grid. Players take turns placing 'X' and 'O' in empty cells. A player wins by simultaneously completing both a line of three and a line of four in two different directions (horizontal, vertical, or diagonal), sharing at most one common mark. If all 25 diamond cells fill without such a combination, the game is a draw.

### Game 7: 4x4 Tic-Tac-Toe
4x4 Tic-Tac-Toe is played on a 4x4 board where each player starts with four tokens arranged alternately along the top and bottom rows. Instead of placing new marks, each turn a player slides one of their existing tokens one step horizontally or vertically into an adjacent empty cell (no diagonal moves or jumping). The first player to align three tokens horizontally, vertically, or diagonally wins. The game is a draw if 60 moves are reached or the next player has no legal move.

### Game 8: Pyramid Tic-Tac-Toe
Pyramid Tic-Tac-Toe is played on a pyramid-shaped board of 9 cells: 1 cell on the top row, 3 cells in the middle row, and 5 cells in the base. Players alternate placing 'X' and 'O' in empty cells. The first player to align three marks horizontally, vertically, or diagonally across the 7 valid winning lines wins; if all 9 cells fill with no winner, the game is a draw.

---

## Smart AI Players

Every Smart AI player inherits from 'bgf::Player<char>' with 'PlayerType::AI' and overrides 'choose_move()':

Reads the current board through the engine's read-only pointer.
then calls 'clone()' to work on a private copy without modifying the live board.
then for each move from 'get_valid_moves()', applies it with 'update_board()', evaluates the position, and reverts it with 'undo_move()'.
and returns the move with the highest score.

Most Smart AI classes use **Minimax** (often with **Alpha-Beta pruning**), scoring AI wins high, opponent wins low, and draws as '0'.