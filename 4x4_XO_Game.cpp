#include "4x4_XO_Game.h"\
#include <algorithm>\
#include <iostream>\
#include <limits>\
\
// ==================== XOBoard ====================\
\
XO4x4_Board::XO4x4_Board()\
    : bgf::Board<char>(4, 4, BLANK) {\
        board[0][0]='O';\
        board[0][1]='X';\
        board[0][2]='O';\
        board[0][3]='X';\
        board[3][0]='X';\
        board[3][1]='O';\
        board[3][2]='X';\
        board[3][3]='O';\
\
}\
\
bool XO4x4_Board::update_board(const bgf::Move<char>& move) {\
    if(!move.has_origin()) return false;\
\
    int x = move.get_x();\
    int y = move.get_y();\
    int moveX = move.get_origin()->first;\
    int moveY = move.get_origin()->second;\
    char sym = move.get_symbol();\
\
    if(!in_bounds(x,y) || !in_bounds(moveX,moveY)){\
        return false;\
        }\
\
    if(board[moveX][moveY] != sym){\
        return false;\
        }\
\
    if(board[x][y] != BLANK){\
        return false;\
        }\
\
    bool adj = (moveX == x && (moveY == y+1 || moveY == y-1)) || (moveY == y && (moveX == x+1 || moveX == x-1));\
    \
    if(!adj){\
        return false;\
        }\
\
\
    board[moveX][moveY] = BLANK;\
    board[x][y] = sym;\
    ++n_moves;\
    return true;\
}\
\
bool XO4x4_Board::undo_move(const bgf::Move<char>& move) {\
    if(!move.has_origin()) return false;\
\
    int x = move.get_x();\
    int y = move.get_y();\
    int moveX = move.get_origin()->first;\
    int moveY = move.get_origin()->second;\
    char sym = move.get_symbol();\
\
    if (!in_bounds(x, y) || !in_bounds(moveX,moveY)) {\
        return false;\
    }\
    if (board[x][y] != sym){\
        return false;\
    }\
    if (board[moveX][moveY] != BLANK){\
        return false;\
    }\
\
\
    board[moveX][moveY] = sym;\
    board[x][y] = BLANK;\
    --n_moves;\
    return true;\
}\
\
bool XO4x4_Board::is_win(const bgf::Player<char>& player) const {\
    char s = player.get_symbol();\
\
    for (int i = 0; i < 4; ++i) {\
        for(int j = 0 ; j < 2; ++j) {\
                if (board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s) {\
\
                return true;\
                }\
        }\
    }\
    for (int i = 0; i < 2; ++i) {\
        for(int j = 0 ; j < 4; ++j) {\
                if (board[i][j] == s && board[i+1][j] == s && board[i+2][j] == s) {\
\
                return true;\
                }\
        }\
    }\
    for (int i = 0; i < 2; ++i) {\
        for(int j = 0 ; j < 2; ++j) {\
                if (board[i][j] == s && board[i+1][j+1] == s && board[i+2][j+2] == s) {\
\
                return true;\
                }\
        }\
    }\
    for (int i = 0; i < 2; ++i) {\
        for(int j = 2 ; j < 4; ++j) {\
                if (board[i][j] == s && board[i+1][j-1] == s && board[i+2][j-2] == s) {\
\
                return true;\
                }\
        }\
    }\
\
    return false;\
}\
\
\
\
bool XO4x4_Board::is_draw(const bgf::Player<char>& player) const {\
    return n_moves >= 60 && !is_win(player);\
}\
\
std::unique_ptr<bgf::Board<char>> XO4x4_Board::clone() const {\
    return std::make_unique<XO4x4_Board>(*this);\
}\
\
std::vector<bgf::Move<char>> XO4x4_Board::get_valid_moves(char symbol) const {\
    std::vector<bgf::Move<char>> moves;\
    \
\
    int dx[4] = {-1, 1, 0, 0};\
    int dy[4] = {0, 0, -1, 1};\
\
    for (int i = 0; i < rows; ++i) {\
        for (int j = 0; j < columns; ++j) {\
            if (board[i][j] == symbol) {\
                for (int d = 0; d < 4; ++d) {\
                    int nx = i + dx[d];\
                    int ny = j + dy[d];\
                    if (in_bounds(nx,ny) && board[nx][ny] == BLANK) {\
                        moves.emplace_back(nx, ny, symbol , i ,j);\
                    }\
                }\
            }\
        }\
    }\
    return moves;\
}\
\
// ==================== XOMinimaxPlayer ====================\
\
XO4x4_MinimaxPlayer::XO4x4_MinimaxPlayer(std::string name, char symbol)\
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {\
}\
\
char XO4x4_MinimaxPlayer::opponent_symbol() const {\
    return (this->symbol == 'X') ? 'O' : 'X';\
}\
\
int XO4x4_MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {\
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);\
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);\
\
    if (sim_board.is_win(self_probe)) return 10 - depth;\
    if (sim_board.is_win(opp_probe)) return depth - 10;\
    if (sim_board.is_draw(self_probe)) return 0;\
\
    if(depth >= 4){\
        return 0;\
    }\
\
    if (is_maximizing) {\
        int best_score = std::numeric_limits<int>::min();\
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {\
            sim_board.update_board(move);\
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));\
            sim_board.undo_move(move);\
        }\
        return best_score;\
    }\
    else {\
        int best_score = std::numeric_limits<int>::max();\
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {\
            sim_board.update_board(move);\
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));\
            sim_board.undo_move(move);\
        }\
        return best_score;\
    }\
}\
 \
std::optional<bgf::Move<char>> XO4x4_MinimaxPlayer::choose_move() {\
    const bgf::Board<char>* board = this->get_board_ptr();\
    if (!board) return std::nullopt;\
\
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();\
    if (!sim_board) return std::nullopt;\
\
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);\
    if (candidates.empty()) return std::nullopt;\
\
    int best_score = std::numeric_limits<int>::min();\
    std::optional<bgf::Move<char>> best_move = std::nullopt;\
\
    for (const auto& move : candidates) {\
        sim_board->update_board(move);\
        int score = minimax(*sim_board, 0, false);\
        sim_board->undo_move(move);\
\
        if (score > best_score) {\
            best_score = score;\
            best_move = move;\
        }\
    }\
\
    return best_move;\
}\
\
// ==================== XOConsoleUI ====================\
\
XO4x4_ConsoleUI::XO4x4_ConsoleUI()\
    : bgf::ConsoleUI<char>(3) {\
}\
\
std::array<std::shared_ptr<bgf::Player<char>>, 2> XO4x4_ConsoleUI::setup_players() {\
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {\
        std::string name = prompt_player_name(label);\
        bgf::PlayerType type = prompt_player_type(label);\
\
        switch (type) {\
        case bgf::PlayerType::RANDOM:\
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);\
        case bgf::PlayerType::AI:\
            return std::make_shared<XO4x4_MinimaxPlayer>(name, symbol);\
        case bgf::PlayerType::HUMAN:\
        default:\
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);\
        }\
        };\
\
    return {\
        create_player("Player X", 'X'),\
        create_player("Player O", 'O')\
    };\
}\
\
std::optional<bgf::Move<char>> XO4x4_ConsoleUI::get_human_move(const bgf::Player<char>& player) {\
    int moveX , moveY ,x, y;\
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()\
        << "), enter piece row , piece col , new row , new col (0 to 3): ";\
\
    while (!(std::cin >> moveX >>moveY >>x >> y) || moveX < 0 || moveX > 3 || moveY < 0 || moveY > 3|| x < 0 || x > 3 || y < 0 || y > 3) {\
        std::cin.clear();\
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');\
        std::cout << "Invalid input. Please enter 4 numbers between 0 and 3: ";\
    }\
\
    return bgf::Move<char>(x, y, player.get_symbol(), moveX ,moveY);\
}
