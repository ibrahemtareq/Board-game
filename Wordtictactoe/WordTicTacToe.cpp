#include "WordTicTacToe.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
WordBoard::WordBoard(const std::string& file):bgf::Board<char>(3,3,EMPTY) { load_dictionary(file); }
void WordBoard::load_dictionary(const std::string& name) {
    std::ifstream in(name);
    if(!in) in.open("Game4_Word/dic.txt");
    if(!in) throw std::runtime_error("Cannot open dic.txt. Keep it in the Game4_Word folder.");
    std::string w;
    while(in>>w) if(w.size()==3) {
        for(char& ch:w) ch=static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        dictionary.insert(w);
    }
}
bool WordBoard::word_at(int r,int c,int dr,int dc) const {
    int er=r+2*dr,ec=c+2*dc;
    if(!in_bounds(er,ec)) return false;
    std::string w;
    for(int i=0;i<3;++i) {
        char ch=board[r+i*dr][c+i*dc];
        if(ch==EMPTY) return false;
        w+=ch;
    }
    return dictionary.count(w)>0;
}
bool WordBoard::has_word() const {
    const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};
    for(int r=0;r<3;++r) for(int c=0;c<3;++c)
        for(const auto& d:dirs) if(word_at(r,c,d[0],d[1])) return true;
    return false;
}
bool WordBoard::update_board(const bgf::Move<char>& m) {
    int r=m.get_x(),c=m.get_y();
    char ch=static_cast<char>(std::toupper(static_cast<unsigned char>(m.get_symbol())));
    if(!in_bounds(r,c)||board[r][c]!=EMPTY||!std::isalpha(static_cast<unsigned char>(ch))) return false;
    char current=(n_moves%2==0)?'X':'O';
    board[r][c]=ch; ++n_moves;
    if(has_word()) winner=current;
    return true;
}
bool WordBoard::is_win(const bgf::Player<char>& p) const {
    return winner!='\0' && winner==p.get_symbol();
}
bool WordBoard::is_draw(const bgf::Player<char>&) const { return n_moves==9 && winner=='\0'; }
bool WordBoard::undo_move(const bgf::Move<char>& m) {
    int r=m.get_x(),c=m.get_y();
    if(!in_bounds(r,c)||board[r][c]==EMPTY) return false;
    board[r][c]=EMPTY; --n_moves; winner='\0';
    return true;
}
std::unique_ptr<bgf::Board<char>> WordBoard::clone() const { return std::make_unique<WordBoard>(*this); }
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> v;
    for(int r=0;r<3;++r) for(int c=0;c<3;++c) if(board[r][c]==EMPTY)
        for(char ch='A';ch<='Z';++ch) v.emplace_back(r,c,ch);
    return v;
}
WordConsoleUI::WordConsoleUI():bgf::ConsoleUI<char>(2){}
std::array<std::shared_ptr<bgf::Player<char>>,2> WordConsoleUI::setup_players() {
    auto make=[this](const std::string& label,char s)->std::shared_ptr<bgf::Player<char>> {
        std::string name=prompt_player_name(label);
        auto type=prompt_player_type(label);
        if(type==bgf::PlayerType::HUMAN)
            return std::make_shared<bgf::Player<char>>(name,s,bgf::PlayerType::HUMAN);
        return std::make_shared<bgf::RandomPlayer<char>>(name,s);
    };
    return {make("Player X",'X'),make("Player O",'O')};
}
std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& p) {
    int r,c; char ch;
    std::cout<<"\n"<<p.get_name()<<" ("<<p.get_symbol()<<"), enter row column letter (e.g. 1 1 A): ";
    while(!(std::cin>>r>>c>>ch)||r<0||r>2||c<0||c>2||!std::isalpha(static_cast<unsigned char>(ch))) {
        std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
        std::cout<<"Invalid input. Enter row (0-2), column (0-2), and a letter: ";
    }
    ch=static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return bgf::Move<char>(r,c,ch);
}
