#pragma once
#include "../BoardGame_Framework.h"
#include <set>
#include <string>
class WordBoard : public bgf::Board<char> {
    static constexpr char EMPTY=' ';
    std::set<std::string> dictionary;
    char winner='\0';
    void load_dictionary(const std::string& file);
    bool word_at(int r,int c,int dr,int dc) const;
    bool has_word() const;
public:
    explicit WordBoard(const std::string& dictionaryFile="dic.txt");
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>,2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
