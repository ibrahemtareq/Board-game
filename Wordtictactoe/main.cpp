#include "WordTicTacToe.h"
#include <iostream>
#include <limits>
int main() {
    try {
        auto ui=std::make_shared<WordConsoleUI>();
        auto board=std::make_shared<WordBoard>("dic.txt");
        auto players=ui->setup_players();
        bgf::GameEngine<char> game(board,players,ui);
        game.run();
    } catch(const std::exception& e) {
        std::cerr<<"Game error: "<<e.what()<<"\n";
        std::cout<<"Press Enter to close...";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n'); std::cin.get();
        return 1;
    }
    std::cout<<"\nPress Enter to close...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n'); std::cin.get();
    return 0;
}
