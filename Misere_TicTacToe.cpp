#include "Misere_TicTacToe.h"
#include <iostream>
#include <limits>

// Player setup and the Smart AI for Misere Tic-Tac-Toe.
static bool misere_has_line(const std::vector<std::vector<char>>& b, char s) {
    for (int i = 0; i < 3; ++i) {
        if (b[i][0] == s && b[i][1] == s && b[i][2] == s) return true;
        if (b[0][i] == s && b[1][i] == s && b[2][i] == s) return true;
    }
    return (b[0][0] == s && b[1][1] == s && b[2][2] == s) ||
           (b[0][2] == s && b[1][1] == s && b[2][0] == s);
}

// Exact Minimax: in Misere, completing a line is a losing move.
class MisereSmartPlayer : public bgf::Player<char> {
public:
    MisereSmartPlayer(const std::string& name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* game_board = this->get_board_ptr();
        if (!game_board) return std::nullopt;
        auto moves = game_board->get_valid_moves(this->symbol);
        if (moves.empty()) return std::nullopt;

        int best_score = -1000;
        std::optional<bgf::Move<char>> best_move;
        auto current = game_board->get_board_matrix();
        for (const auto& move : moves) {
            auto next = current;
            next[move.get_x()][move.get_y()] = this->symbol;
            int score = minimax(next, opponent(this->symbol), 1);
            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }
        return best_move;
    }

private:
    static char opponent(char s) { return s == 'X' ? 'O' : 'X'; }

    int minimax(std::vector<std::vector<char>>& b, char turn, int depth) const {
        // The player who just moved loses if they made a line.
        char previous = opponent(turn);
        if (misere_has_line(b, previous))
            return previous == this->symbol ? -10 + depth : 10 - depth;

        bool full = true;
        for (const auto& row : b)
            for (char cell : row) if (cell == ' ') full = false;
        if (full) return 0;

        bool maximizing = (turn == this->symbol);
        int best = maximizing ? -1000 : 1000;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (b[r][c] != ' ') continue;
                b[r][c] = turn;
                int score = minimax(b, opponent(turn), depth + 1);
                b[r][c] = ' ';
                if (maximizing) best = std::max(best, score);
                else best = std::min(best, score);
            }
        }
        return best;
    }
};

static std::shared_ptr<bgf::Player<char>> make_simple_player(
    const std::string& name, char symbol, int type_choice) {
    if (type_choice == 2)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type_choice == 3)
        return std::make_shared<MisereSmartPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

static int ask_player_type(const std::string& label) {
    int choice;
    std::cout << "Choose " << label << " type:\n1. Human\n2. Random Computer\n3. Smart AI\n> ";
    while (!(std::cin >> choice) || (choice < 1 || choice > 3)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter 1, 2, or 3: ";
    }
    return choice;
}

static std::string ask_player_name(const std::string& label) {
    std::string name;
    std::cout << "Enter " << label << " name: ";
    std::getline(std::cin >> std::ws, name);
    return name;
}

// ==================== Game 5: Misere Tic-Tac-Toe ====================

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    if (!in_bounds(row, col) || board[row][col] != BLANK)
        return false;

    board[row][col] = move.get_symbol();
    ++n_moves;
    return true;
}

bool MisereBoard::has_line(char symbol) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol)
            return true;
        if (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)
            return true;
    }

    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol)
        return true;
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol)
        return true;

    return false;
}

// Misere has no normal winning line: making a line means that the player loses.
bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9;
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            if (board[row][col] == BLANK)
                moves.emplace_back(row, col, symbol);
    return moves;
}

MisereConsoleUI::MisereConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    std::string name_x = ask_player_name("Player X");
    int type_x = ask_player_type("Player X");
    std::string name_o = ask_player_name("Player O");
    int type_o = ask_player_type("Player O");

    return { make_simple_player(name_x, 'X', type_x),
             make_simple_player(name_o, 'O', type_o) };
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-2): ";
    while (!(std::cin >> row >> col) || row < 0 || row > 2 || col < 0 || col > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid coordinates. Enter two values from 0 to 2: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}

// Standalone main: compile this file separately to run this game.

int main() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    return 0;
}
