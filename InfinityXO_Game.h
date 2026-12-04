#pragma once
#include "BoardGame_Framework.h"
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class InfinityXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::deque<std::pair<int, int>> x_history;
    std::deque<std::pair<int, int>> o_history;

public:
    InfinityXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityXOMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim, int depth, bool maximizing) const;

public:
    InfinityXOMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class InfinityXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityXOConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
