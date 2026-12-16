#include "FiveByFive.h"
#include <iostream>
#include <limits>
int main() {
    auto ui=std::make_shared<FiveByFiveConsoleUI>();
    auto board=std::make_shared<FiveByFiveBoard>();
    auto players=ui->setup_players();
    bgf::GameEngine<char> game(board,players,ui);
    game.run();
    std::cout<<"\nPress Enter to close...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n'); std::cin.get();
    return 0;
}
