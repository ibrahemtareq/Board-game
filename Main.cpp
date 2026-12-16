#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include <iostream>
#include "InfinityXO_Game.h"
#include "Numerical_Game.h"
#include "PyramidGame.h"
#include "4x4_XO_Game.h"
#include "Misere_TicTacToe.h"
#include "Diamond_Tic-Tac-Toe.h"
#include "memory_game.h"
#include "four_in_a_row.h"
#include "sus.h"
#include "FiveByFive.h"
#include "WordTicTacToe.h"

void play_xo() {
auto ui = std::make_shared<XOConsoleUI>();
auto board = std::make_shared<XOBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}
void play_infinity_xo() {
auto ui = std::make_shared<InfinityXOConsoleUI>();
auto board = std::make_shared<InfinityXOBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}
void play_numerical_xo() {
auto ui = std::make_shared<NumericalConsoleUI>();
auto board = std::make_shared<NumericalBoard>();
auto players = ui->setup_players();

bgf::GameEngine<int> game(board, players, ui);  
game.run();

}
void play_pyramid_xo() {
auto ui = std::make_shared<PyramidConsoleUI>();
auto board = std::make_shared<PyramidBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}
void play_4x4_xo() {
auto ui = std::make_shared<XO4x4_ConsoleUI>();
auto board = std::make_shared<XO4x4_Board>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

void play_diamond(){
auto ui = std::make_shared<DiamondConsoleUI>();
auto board = std::make_shared<DiamondBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

void play_misere(){
auto ui = std::make_shared<MisereConsoleUI>();
auto board = std::make_shared<MisereBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

void play_memory(){
auto ui = std::make_shared<MemoryConsoleUI>();
auto board = std::make_shared<MemoryBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

void play_4inRow(){
auto ui = std::make_shared<FourInARowConsoleUI>();
auto board = std::make_shared<FourInARowBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

void play_sus(){
auto ui = std::make_shared<SUSConsoleUI>();
auto board = std::make_shared<SUSBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

void play_fivebyfive(){
auto ui = std::make_shared<FiveByFiveConsoleUI>();
auto board = std::make_shared<FiveByFiveBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

void play_word(){
auto ui = std::make_shared<WordConsoleUI>();
auto board = std::make_shared<WordBoard>();
auto players = ui->setup_players();

bgf::GameEngine<char> game(board, players, ui);  
game.run();

}

int main() {
while (true) {
std::cout << "\n==============================\n"
<< "   FCAI Board Games Menu\n"
<< "==============================\n"
<< "1. Classic X-O (3x3)\n"
<< "2. Infinity X-O\n"
<< "3. Numerical X-O\n"
<< "4. Pyramid X-O\n"
<< "5. 4x4 X-O\n"
<< "6. Diamond Tic Tac Toe\n"
<< "7. Misere Tic Tac Toe\n"
<< "8. Memory Tic Tac Toe\n"
<< "9. Four In Row\n"
<< "10. SUS\n"
<< "11. 5x5 Tic Tac Toe\n"
<< "12. Word Tic Tac Toe\n"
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
        play_xo();  
        break;  
    case 2:  
        play_infinity_xo();  
        break;  
    case 3:  
        play_numerical_xo();  
        break;  
    case 4:  
        play_pyramid_xo();  
        break;  
    case 5:  
        play_4x4_xo();  
        break;  
    case 6:  
        play_diamond();  
        break;  
    case 7:  
        play_misere();  
        break;  
    case 8:  
        play_memory();  
        break;  
    case 9:  
        play_4inRow();  
        break;  
    case 10:  
        play_sus();  
        break;  
    case 11:  
        play_fivebyfive();  
        break;  
    case 12:  
        play_word();  
        break;  
    default:  
        std::cout << "Invalid choice. Try again.\n";  
        break;  
    }  
}  
return 0;

}
