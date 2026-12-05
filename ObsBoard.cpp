#include "ObsBoard.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>

ObsBoard::ObsBoard() : bgf::Board<char>(size, size, blank) {}

namespace {
    bool random_obstacles = true;
}

bool ObsBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    char s = move.get_symbol();

    if (!in_bounds(r, c) || board[r][c] != blank || s == blank || s == obstacle)
        return false;

    board[r][c] = s;
    n_moves++;

    if (n_moves % 2 == 0) {
        vector<pair<int, int>> added;

        if (random_obstacles) {
            vector<pair<int, int>> cells;
            for (int i = 0; i < size; i++)
                for (int j = 0; j < size; j++)
                    if (board[i][j] == blank) cells.push_back({i, j});

            static mt19937 rng(random_device{}());
            shuffle(cells.begin(), cells.end(), rng);

            for (int k = 0; k < 2 && k < static_cast<int>(cells.size()); k++) {
                board[cells[k].first][cells[k].second] = obstacle;
                added.push_back(cells[k]);
            }
        }
        round_obstacles.push_back(added);
    }
    return true;
}

bool ObsBoard::undo_move(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    if (!in_bounds(r, c) || board[r][c] != move.get_symbol())
        return false;

    if (n_moves % 2 == 0 && !round_obstacles.empty()) {
        for (auto [i, j] : round_obstacles.back())
            board[i][j] = blank;
        round_obstacles.pop_back();
    }
    board[r][c] = blank;
    n_moves--;
    return true;
}

bool ObsBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int r = 0; r < size; r++)
        for (int c = 0; c < size; c++)
            for (auto& d : dirs) {
                int k = 0;
                while (k < winLen && in_bounds(r + k * d[0], c + k * d[1])
                       && board[r + k * d[0]][c + k * d[1]] == s)
                    k++;
                if (k == winLen) return true;
            }
    return false;
}

bool ObsBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    for (const auto& row : board)
        for (char ch : row)
            if (ch == blank) return false;
    return true;
}

unique_ptr<bgf::Board<char>> ObsBoard::clone() const {
    return make_unique<ObsBoard>(*this);
}

vector<bgf::Move<char>> ObsBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int r = 0; r < size; r++)
        for (int c = 0; c < size; c++)
            if (board[r][c] == blank)
                moves.emplace_back(r, c, symbol);
    return moves;
}

ObsMinimaxPlayer::ObsMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

char ObsMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int ObsMinimaxPlayer::evaluate(bgf::Board<char>& b, char me, char opp) const {
    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    const int weights[5] = {0, 1, 10, 100, 1000};
    int score = 0;

    for (int r = 0; r < b.get_rows(); r++)
        for (int c = 0; c < b.get_columns(); c++)
            for (auto& d : dirs) {
                if (!b.in_bounds(r + 3 * d[0], c + 3 * d[1])) continue;

                int mine = 0, theirs = 0;
                bool blocked = false;
                for (int k = 0; k < 4; k++) {
                    char cell = b.get_cell(r + k * d[0], c + k * d[1]);
                    if (cell == me) mine++;
                    else if (cell == opp) theirs++;
                    else if (cell == '#') blocked = true;
                }
                if (blocked) continue;
                if (theirs == 0) score += weights[mine];
                if (mine == 0) score -= weights[theirs];
            }
    return score;
}

int ObsMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing) const {
    char opp = opponent_symbol();
    bgf::Player<char> opponent("", opp, bgf::PlayerType::AI);

    if (b.is_win(*this)) return winScore + depth;
    if (b.is_win(opponent)) return -winScore - depth;

    char current = maximizing ? symbol : opp;
    auto moves = b.get_valid_moves(current);

    if (moves.empty()) return 0;
    if (depth == 0) return evaluate(b, symbol, opp);

    int best = maximizing ? -1000000 : 1000000;

    for (const auto& m : moves) {
        if (!b.update_board(m)) continue;
        int value = minimax(b, depth - 1, alpha, beta, !maximizing);
        b.undo_move(m);

        if (maximizing) {
            best = max(best, value);
            alpha = max(alpha, best);
        } else {
            best = min(best, value);
            beta = min(beta, best);
        }
        if (beta <= alpha) break;
    }
    return best;
}

optional<bgf::Move<char>> ObsMinimaxPlayer::choose_move() {
    if (!boardPtr) return nullopt;

    auto copy = boardPtr->clone();
    if (!copy) return nullopt;

    if(auto* oc = dynamic_cast<ObsBoard*>(copy.get())){
        oc->random_obstacles = false;
    }

    optional<bgf::Move<char>> bestMove;
    int bestValue = -1000000;

    for (const auto& m : copy->get_valid_moves(symbol)) {
        if (!copy->update_board(m)) continue;
        int value = minimax(*copy, maxDepth, -1000000, 1000000, false);
        copy->undo_move(m);

        if (!bestMove || value > bestValue) {
            bestValue = value;
            bestMove = m;
        }
    }
    return bestMove;
}

ObsConsoleUI::ObsConsoleUI() : bgf::ConsoleUI<char>(3) {}

shared_ptr<bgf::Player<char>> ObsConsoleUI::create_player(const string& label, char symbol) {
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM)
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return make_shared<ObsMinimaxPlayer>(name, symbol);
    return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

array<shared_ptr<bgf::Player<char>>, 2> ObsConsoleUI::setup_players() {
    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

optional<bgf::Move<char>> ObsConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-5): ";

    if (!(cin >> r >> c)) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}