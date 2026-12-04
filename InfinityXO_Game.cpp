#include "InfinityXO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

InfinityXOBoard::InfinityXOBoard()
    : bgf::Board<char>(3, 3, BLANK) {}

bool InfinityXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    auto& hist = (sym == 'X') ? x_history : o_history;
    if (hist.size() == 3) {
        auto [ox, oy] = hist.front();
        hist.pop_front();
        board[ox][oy] = BLANK;
        --n_moves;
    }

    board[x][y] = sym;
    hist.emplace_back(x, y);
    ++n_moves;
    return true;
}

bool InfinityXOBoard::undo_move(const bgf::Move<char>&) {
    return false;
}

bool InfinityXOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s))
            return true;
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityXOBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> InfinityXOBoard::clone() const {
    auto copy = std::make_unique<InfinityXOBoard>();
    copy->board = this->board;
    copy->n_moves = this->n_moves;
    copy->x_history = this->x_history;
    copy->o_history = this->o_history;
    return copy;
}

std::vector<bgf::Move<char>> InfinityXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

InfinityXOMinimaxPlayer::InfinityXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char InfinityXOMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int InfinityXOMinimaxPlayer::minimax(bgf::Board<char>& sim, int depth, bool maximizing) const {
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim.is_win(me)) return 10 - depth;
    if (sim.is_win(opp)) return depth - 10;
    if (depth >= 4) return 0;

    auto moves = sim.get_valid_moves(maximizing ? symbol : opponent_symbol());
    if (moves.empty()) return 0;

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            auto temp = sim.clone();
            temp->update_board(m);
            best = std::max(best, minimax(*temp, depth + 1, false));
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            auto temp = sim.clone();
            temp->update_board(m);
            best = std::min(best, minimax(*temp, depth + 1, true));
        }
        return best;
    }
}

std::optional<bgf::Move<char>> InfinityXOMinimaxPlayer::choose_move() {
    const auto* board = get_board_ptr();
    if (!board) return std::nullopt;

    auto candidates = board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int bestScore = std::numeric_limits<int>::min();
    bgf::Move<char> bestMove = candidates[0];

    for (const auto& m : candidates) {
        auto temp = board->clone();
        temp->update_board(m);
        int score = minimax(*temp, 0, false);
        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
        }
    }
    return bestMove;
}

InfinityXOConsoleUI::InfinityXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityXOConsoleUI::setup_players() {
    auto make = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        auto type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<InfinityXOMinimaxPlayer>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    };

    return { make("Player X", 'X'), make("Player O", 'O') };
}

std::optional<bgf::Move<char>> InfinityXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
