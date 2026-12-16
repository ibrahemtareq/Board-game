#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
#include <array>
#include <optional>

class PyramidBoard : public bgf::Board<char>{
private:
static constexpr char BLANK = ' ';
static constexpr char DEAD = '#';
bool is_dead_cell(int x , int y) const;
public:
PyramidBoard();

bool update_board(const bgf::Move<char>& move) override;  
bool undo_move(const bgf::Move<char>& move) override;  
bool is_win(const bgf::Player<char>& player) const override;  
bool is_draw(const bgf::Player<char>& player) const override;  

std::unique_ptr<bgf::Board<char>> clone() const override;  
std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
PyramidConsoleUI();

std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;  
std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

};
