#include "FourBoard.h"
#include "BoardGame_Framework.h"
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <limits>

FourBoard::FourBoard() : bgf::Board<char>(4,4, ' ') {
    board [0][0] = 'O';
    board [0][1] = 'X';
    board [0][2] = 'O';
    board [0][3] = 'X';
    board [3][0] = 'X';
    board [3][1] = 'O';
    board [3][2] = 'X';
    board [3][3] = 'O';
}
bool FourBoard::update_board(const bgf::Move<char>& move){
    if (!move.has_origin()) return false;

    int x = move.get_x(), y = move.get_y();
    int fromx = move.get_origin()->first;
    int fromy = move.get_origin()->second;

    if(!in_bounds(x, y) || !in_bounds(fromx, fromy)) return false;
    if(board[fromx][fromy] != move.get_symbol()) return false;
    if(board[x][y] != ' ') return false;
    if(abs(x - fromx) + abs(y - fromy) != 1) return false;

    board[fromx][fromy] = ' ';
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}
bool FourBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();
    int dx[4] = {0, 1, 1, 1};
    int dy[4] = {1, 0, 1, -1};

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < columns; j++){
            for(int d = 0; d <4; d++){
                int count = 0;
                for(int k = 0; k < winLen; k++){
                    int x = i + k * dx[d];
                    int y = j + k * dy[d];

                    if(in_bounds(x, y) && board[x][y] == symbol){
                         count++;
                    }
                    else break;
                    }
                    if(count == winLen) return true;
                }
            }
        }
    return false;
}

bool FourBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves >= 100 && !is_win(player);
}

bool FourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int x = move.get_x(), y = move.get_y();
    int fromx = move.get_origin()->first;
    int fromy = move.get_origin()->second;

    if (!in_bounds(x, y) || !in_bounds(fromx, fromy)) return false;
    if (board[x][y] != move.get_symbol()) return false;
    if (board[fromx][fromy] != ' ') return false;

    board[x][y] = ' ';
    board[fromx][fromy] = move.get_symbol();
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> FourBoard::clone() const {
    return std::make_unique<FourBoard>(*this);
}

std::vector<bgf::Move<char>> FourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;
            for (int d = 0; d < 4; ++d) {
                int nx = i + dx[d], ny = j + dy[d];
                if (in_bounds(nx, ny) && board[nx][ny] == ' ')
                    moves.push_back(bgf::Move<char>(nx, ny, symbol, i, j));
            }
        }
    }
    return moves;
}

// ==================== FourBoardMinimaxPlayer ====================

FourBoardMinimaxPlayer::FourBoardMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char FourBoardMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourBoardMinimaxPlayer::score_lines(bgf::Board<char>& b, char who) const {
    int dx[4] = {0, 1, 1, 1};
    int dy[4] = {1, 0, 1, -1};
    int total = 0;

    for (int i = 0; i < b.get_rows(); ++i) {
        for (int j = 0; j < b.get_columns(); ++j) {
            for (int d = 0; d < 4; ++d) {
                int mine = 0, empty = 0, theirs = 0;
                bool inside = true;
                for (int k = 0; k < 3; ++k) {
                    int x = i + k * dx[d];
                    int y = j + k * dy[d];
                    if (!b.in_bounds(x, y)) { inside = false; break; }
                    char cell = b.get_cell(x, y);
                    if (cell == who) ++mine;
                    else if (cell == ' ') ++empty;
                    else ++theirs;
                }
                if (!inside || theirs > 0) continue;
                if (mine == 3) total += 100;
                else if (mine == 2 && empty == 1) total += 10;
                else if (mine == 1 && empty == 2) total += 1;
            }
        }
    }
    return total;
}

int FourBoardMinimaxPlayer::evaluate(bgf::Board<char>& b) const {
    return score_lines(b, this->symbol) - score_lines(b, opponent_symbol());
}

int FourBoardMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int alpha,
                                    int beta, bool maximizing) const {
    bgf::Player<char> me("me", this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::AI);

    if (b.is_win(opp)) return -(winScore - depth);
    if (b.is_win(me)) return +(winScore - depth);
    if (b.is_draw(me) || depth >= maxDepth) return evaluate(b);

    if (maximizing) {
        int best = -winScore;
        std::vector<bgf::Move<char>> moves = b.get_valid_moves(this->symbol);
        for (const bgf::Move<char>& m : moves) {
            b.update_board(m);
            best = std::max(best, minimax(b, depth + 1, alpha, beta, false));
            b.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }

    int best = winScore;
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(opponent_symbol());
    for (const bgf::Move<char>& m : moves) {
        b.update_board(m);
        best = std::min(best, minimax(b, depth + 1, alpha, beta, true));
        b.undo_move(m);
        beta = std::min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> FourBoardMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int bestScore = -winScore;
    bgf::Move<char> bestMove = moves[0];

    for (const bgf::Move<char>& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, 1, -winScore, winScore, false);
        sim->undo_move(m);

        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
        }
    }
    return bestMove;
}

// ==================== FourBoardUI ====================

FourBoardUI::FourBoardUI() : bgf::ConsoleUI<char>(3) {}

std::shared_ptr<bgf::Player<char>>
FourBoardUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::AI)
        return std::make_shared<FourBoardMinimaxPlayer>(name, symbol);
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourBoardUI::setup_players() {
    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>>
FourBoardUI::get_human_move(const bgf::Player<char>& player) {
    const bgf::Board<char>* b = player.get_board_ptr();
    if (!b) return std::nullopt;

    std::vector<bgf::Move<char>> moves = b->get_valid_moves(player.get_symbol());
    if (moves.empty()) {
        std::cout << "No legal move for " << player.get_name() << ".\n";
        return std::nullopt;
    }

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), slide one of your pieces to a free neighbour cell.\n";

    while (true) {
        int fromx, fromy, tox, toy;
        std::cout << "Enter: from_row from_col to_row to_col > ";
        if (!(std::cin >> fromx >> fromy >> tox >> toy)) {
            if (std::cin.eof()) std::exit(0);
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        for (const bgf::Move<char>& m : moves) {
            std::optional<std::pair<int, int>> o = m.get_origin();
            if (o && o->first == fromx && o->second == fromy &&
                m.get_x() == tox && m.get_y() == toy)
                return m;
        }

        const bgf::Move<char>& ex = moves[0];
        std::cout << "Illegal move. Example: " << ex.get_origin()->first << " "
                  << ex.get_origin()->second << " " << ex.get_x() << " "
                  << ex.get_y() << "\n";
    }
}