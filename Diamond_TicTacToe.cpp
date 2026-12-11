#include "Diamond_TicTacToe.h"
#include <iostream>
#include <limits>

// Player setup and a depth-limited Smart AI for Diamond Tic-Tac-Toe.
static bool diamond_cell_valid(int row, int col) {
    if (row < 0 || row >= 5 || col < 0 || col >= 5) return false;
    int d = (row < 2) ? 2 - row : row - 2;
    return col >= d && col <= 4 - d;
}

static bool diamond_has_line(const std::vector<std::vector<char>>& b,
                             char symbol, int length, int direction) {
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c) {
        bool ok = true;
        for (int k = 0; k < length; ++k) {
            int rr = r + k * dr[direction], cc = c + k * dc[direction];
            if (!diamond_cell_valid(rr, cc) || b[rr][cc] != symbol) { ok = false; break; }
        }
        if (ok) return true;
    }
    return false;
}

static bool diamond_is_winner(const std::vector<std::vector<char>>& b, char s) {
    for (int a = 0; a < 4; ++a) if (diamond_has_line(b, s, 3, a))
        for (int d = 0; d < 4; ++d)
            if (d != a && diamond_has_line(b, s, 4, d)) return true;
    return false;
}

// A short Minimax search with a simple line-potential score for the larger board.
class DiamondSmartPlayer : public bgf::Player<char> {
public:
    DiamondSmartPlayer(const std::string& name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* game_board = this->get_board_ptr();
        if (!game_board) return std::nullopt;
        auto moves = game_board->get_valid_moves(this->symbol);
        if (moves.empty()) return std::nullopt;
        auto position = game_board->get_board_matrix();
        int best = -100000;
        std::optional<bgf::Move<char>> choice;
        for (const auto& move : moves) {
            position[move.get_x()][move.get_y()] = this->symbol;
            int score = search(position, other(this->symbol), 2, 1);
            position[move.get_x()][move.get_y()] = ' ';
            if (score > best) { best = score; choice = move; }
        }
        return choice;
    }

private:
    static char other(char s) { return s == 'X' ? 'O' : 'X'; }

    int evaluate(const std::vector<std::vector<char>>& b) const {
        if (diamond_is_winner(b, this->symbol)) return 5000;
        if (diamond_is_winner(b, other(this->symbol))) return -5000;

        int score = 0;
        const int dr[4] = {0, 1, 1, 1};
        const int dc[4] = {1, 0, 1, -1};
        // Reward open segments that could become the required 3- or 4-cell lines.
        for (int len : {3, 4}) for (int dir = 0; dir < 4; ++dir) {
            for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c) {
                int mine = 0, theirs = 0;
                for (int k = 0; k < len; ++k) {
                    int rr = r + k * dr[dir], cc = c + k * dc[dir];
                    if (!diamond_cell_valid(rr, cc)) { theirs = 99; break; }
                    char v = b[rr][cc];
                    if (v == this->symbol) ++mine;
                    else if (v == other(this->symbol)) ++theirs;
                }
                if (theirs == 0) {
                    if (len == 3) score += (mine == 1 ? 2 : mine == 2 ? 12 : 0);
                    else score += (mine == 1 ? 1 : mine == 2 ? 8 : mine == 3 ? 30 : 0);
                }
                int opp = 0, own = 0;
                for (int k = 0; k < len; ++k) {
                    int rr = r + k * dr[dir], cc = c + k * dc[dir];
                    if (!diamond_cell_valid(rr, cc)) { own = 99; break; }
                    char v = b[rr][cc];
                    if (v == other(this->symbol)) ++opp;
                    else if (v == this->symbol) ++own;
                }
                if (own == 0) {
                    if (len == 3) score -= (opp == 1 ? 2 : opp == 2 ? 14 : 0);
                    else score -= (opp == 1 ? 1 : opp == 2 ? 9 : opp == 3 ? 35 : 0);
                }
            }
        }
        return score;
    }

    int search(std::vector<std::vector<char>>& b, char turn, int depth, int ply) const {
        if (diamond_is_winner(b, this->symbol)) return 5000 - ply;
        if (diamond_is_winner(b, other(this->symbol))) return -5000 + ply;
        if (depth == 0) return evaluate(b);

        bool has_move = false;
        int best = (turn == this->symbol) ? -100000 : 100000;
        for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c) {
            if (!diamond_cell_valid(r, c) || b[r][c] != ' ') continue;
            has_move = true;
            b[r][c] = turn;
            int value = search(b, other(turn), depth - 1, ply + 1);
            b[r][c] = ' ';
            if (turn == this->symbol) best = std::max(best, value);
            else best = std::min(best, value);
        }
        return has_move ? best : 0;
    }
};

static std::shared_ptr<bgf::Player<char>> make_simple_player(
    const std::string& name, char symbol, int type_choice) {
    if (type_choice == 2)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type_choice == 3)
        return std::make_shared<DiamondSmartPlayer>(name, symbol);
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

// ==================== Game 6: Diamond Tic-Tac-Toe ====================

// The 5x5 matrix uses a diamond mask with row widths 1, 3, 5, 3, 1 (13 playable cells).
DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, BLANK) {}

bool DiamondBoard::is_valid_cell(int row, int col) const {
    if (!in_bounds(row, col)) return false;
    int distance_from_middle = (row < 2) ? 2 - row : row - 2;
    return col >= distance_from_middle && col <= 4 - distance_from_middle;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    if (!is_valid_cell(row, col) || board[row][col] != BLANK)
        return false;

    board[row][col] = move.get_symbol();
    ++n_moves;
    return true;
}

// direction: 0 = horizontal, 1 = vertical, 2 = diagonal down-right, 3 = diagonal down-left.
bool DiamondBoard::has_line(char symbol, int length, int direction) const {
    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            if (!is_valid_cell(row, col)) continue;

            bool complete = true;
            for (int step = 0; step < length; ++step) {
                int r = row + step * dr[direction];
                int c = col + step * dc[direction];
                if (!is_valid_cell(r, c) || board[r][c] != symbol) {
                    complete = false;
                    break;
                }
            }
            if (complete) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    // Need a line of 3 and a line of 4 in two different directions.
    for (int dir3 = 0; dir3 < 4; ++dir3) {
        if (!has_line(symbol, 3, dir3)) continue;
        for (int dir4 = 0; dir4 < 4; ++dir4) {
            if (dir4 != dir3 && has_line(symbol, 4, dir4))
                return true;
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 13;
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < 5; ++row)
        for (int col = 0; col < 5; ++col)
            if (is_valid_cell(row, col) && board[row][col] == BLANK)
                moves.emplace_back(row, col, symbol);
    return moves;
}

std::vector<std::vector<char>> DiamondBoard::get_display_matrix() const {
    return board;
}

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(2) {}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() != 5) return;

    std::cout << "\nDiamond Tic-Tac-Toe (enter row and column):\n";
    for (int row = 0; row < 5; ++row) {
        int indent = (row < 2) ? 2 - row : row - 2;
        std::cout << std::string(indent * 3, ' ');
        for (int col = 0; col < 5; ++col) {
            int d = (row < 2) ? 2 - row : row - 2;
            if (col < d || col > 4 - d) continue;
            std::cout << "(" << row << "," << col << ")" << matrix[row][col] << "  ";
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    std::string name_x = ask_player_name("Player X");
    int type_x = ask_player_type("Player X");
    std::string name_o = ask_player_name("Player O");
    int type_o = ask_player_type("Player O");

    return { make_simple_player(name_x, 'X', type_x),
             make_simple_player(name_o, 'O', type_o) };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column: ";
    while (!(std::cin >> row >> col) || row < 0 || row >= 5 || col < 0 || col >= 5) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid coordinates. Enter values from 0 to 4: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}

// Standalone main: compile this file separately to run this game.

int main() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    return 0;
}
