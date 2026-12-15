#include "sus.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus_sequences() const {
    int total = 0;

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') {
            ++total;
        }
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S') {
            ++total;
        }
    }

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') {
        ++total;
    }
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') {
        ++total;
    }

    return total;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (sym != 'S' && sym != 'U') {
        return false;
    }

    int before = count_sus_sequences();
    board[x][y] = sym;
    ++n_moves;
    int after = count_sus_sequences();

    int points_earned = after - before;
    if (sym == 'S') {
        score_S += points_earned;
    } else {
        score_U += points_earned;
    }

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != sym) {
        return false;
    }

    int before = count_sus_sequences();
    board[x][y] = BLANK;
    --n_moves;
    int after = count_sus_sequences();

    int points_removed = before - after;
    if (sym == 'S') {
        score_S -= points_removed;
    } else {
        score_U -= points_removed;
    }

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    char sym = player.get_symbol();
    if (sym == 'S') return score_S > score_U;
    if (sym == 'U') return score_U > score_S;
    return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == 9 && score_S == score_U;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

int SUSBoard::get_score(char symbol) const {
    return (symbol == 'S') ? score_S : score_U;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(SUSBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (sim_board.get_n_moves() == 9) {
        int my_score = sim_board.get_score(this->symbol);
        int opp_score = sim_board.get_score(opponent_symbol());
        return (my_score - opp_score) * 10;
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth + 1, alpha, beta, true);
            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<SUSBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (Letter S)", 'S'),
        create_player("Player 2 (Letter U)", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (0-2) and col (0-2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}