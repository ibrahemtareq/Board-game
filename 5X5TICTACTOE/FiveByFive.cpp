#include "FiveByFive.h"
#include <iostream>
#include <limits>
FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5,5,EMPTY) {}
int FiveByFiveBoard::count_three(char s) const {
    const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};
    int count=0;
    for(int r=0;r<5;++r) for(int c=0;c<5;++c) {
        if(board[r][c]!=s) continue;
        for(const auto& d:dirs) {
            int er=r+2*d[0], ec=c+2*d[1];
            if(!in_bounds(er,ec)) continue;
            if(board[r+d[0]][c+d[1]]==s && board[er][ec]==s) ++count;
        }
    }
    return count;
}
bool FiveByFiveBoard::update_board(const bgf::Move<char>& m) {
    int r=m.get_x(), c=m.get_y(); char s=m.get_symbol();
    if(!in_bounds(r,c)||board[r][c]!=EMPTY||(s!='X'&&s!='O')) return false;
    board[r][c]=s; ++n_moves; return true;
}
bool FiveByFiveBoard::is_win(const bgf::Player<char>& p) const {
    if(n_moves!=24) return false;
    char other=p.get_symbol()=='X'?'O':'X';
    return count_three(p.get_symbol())>count_three(other);
}
bool FiveByFiveBoard::is_lose(const bgf::Player<char>& p) const {
    if(n_moves!=24) return false;
    char other=p.get_symbol()=='X'?'O':'X';
    return count_three(other)>count_three(p.get_symbol());
}
bool FiveByFiveBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves==24 && count_three('X')==count_three('O');
}
bool FiveByFiveBoard::undo_move(const bgf::Move<char>& m) {
    int r=m.get_x(),c=m.get_y();
    if(!in_bounds(r,c)||board[r][c]==EMPTY) return false;
    board[r][c]=EMPTY; --n_moves; return true;
}
std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char s) const {
    std::vector<bgf::Move<char>> v;
    for(int r=0;r<5;++r) for(int c=0;c<5;++c)
        if(board[r][c]==EMPTY) v.emplace_back(r,c,s);
    return v;
}
FiveByFiveConsoleUI::FiveByFiveConsoleUI():bgf::ConsoleUI<char>(2){}
std::array<std::shared_ptr<bgf::Player<char>>,2> FiveByFiveConsoleUI::setup_players() {
    auto make=[this](const std::string& label,char s)->std::shared_ptr<bgf::Player<char>> {
        std::string name=prompt_player_name(label);
        auto type=prompt_player_type(label);
        if(type==bgf::PlayerType::HUMAN)
            return std::make_shared<bgf::Player<char>>(name,s,bgf::PlayerType::HUMAN);
        return std::make_shared<bgf::RandomPlayer<char>>(name,s);
    };
    return {make("Player X",'X'),make("Player O",'O')};
}
std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& p) {
    int r,c;
    std::cout<<"\n"<<p.get_name()<<" ("<<p.get_symbol()<<"), enter row and column (0-4): ";
    while(!(std::cin>>r>>c)||r<0||r>4||c<0||c>4) {
        std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
        std::cout<<"Invalid input. Enter row and column from 0 to 4: ";
    }
    return bgf::Move<char>(r,c,p.get_symbol());
}
