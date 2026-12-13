#include "NumBoard.h"
#include "BoardGame_Framework.h"
#include <ios>
#include <limits>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdlib>
using namespace std;

const int lines[8][3][2] = {
    {{0,0},{0,1},{0,2}},{{1,0},{1,1},{1,2}},{{2,0},{2,1},{2,2}},
    {{0,0},{1,0},{2,0}},{{0,1},{1,1},{2,1}},{{0,2},{1,2},{2,2}},
    {{0,0},{1,1},{2,2}},{{0,2},{1,1},{2,0}}
};

// ==================== NumBoard ====================

NumBoard::NumBoard() : bgf::Board<char>(3, 3, blank) {}

bool NumBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    int val = move.get_symbol() - '0';

    if(!in_bounds(x, y) || board[x][y] != blank) return false;
    if(val < 1 || val > 9 || used[val]) return false;

    board[x][y] = move.get_symbol();
    used[val] = true;
    ++n_moves;
    return true;
}

bool NumBoard::undo_move(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    int val = move.get_symbol() - '0';

    if(!in_bounds(x, y) || board[x][y] == blank) return false;
    board[x][y] = blank;
    used[val] = false;
    --n_moves;
    return true;
}

bool NumBoard::is_win(const bgf::Player<char> &player) const{
    for(int i = 0; i < 8; ++i){
        int sum = 0;
        bool full = true;
        for(int j = 0; j < 3; ++j){
            char c = board[lines[i][j][0]][lines[i][j][1]];
            if(c == blank){
                full = false;
                break;
            }
            sum += (c - '0');
        }
        if(full && sum == 15) return true;
    }
    return false;
}

bool NumBoard::is_draw(const bgf::Player<char> &player) const{
    return n_moves == 9 && !is_win(player);
}

unique_ptr<bgf::Board<char>> NumBoard::clone() const{
    return make_unique<NumBoard>(*this);
}

vector<bgf::Move<char>> NumBoard::get_valid_moves(char symbol) const{
    vector<bgf::Move<char>> moves;
    for(int i = 0; i < 3; ++i){
        for( int j = 0; j < 3; ++j){
            if (board[i][j] == blank) {
                if(symbol == 'X'){
                    for(int n = 1; n <= 9; n += 2){
                        if(!used[n]) moves.push_back(bgf::Move<char>(i, j , '0' + n));
                    }
                }
                else if(symbol == 'O'){
                    for (int n = 2; n <= 8; n += 2){
                        if(!used[n]) moves.push_back(bgf::Move<char>(i, j , '0' + n));
                    }
                }
            }
        }
    }
    return moves;
}

vector<int> NumBoard::get_available_numbers(char symbol) const{
    vector<int> nums;
    if(symbol == 'X'){
        for (int n = 1; n <= 9; n += 2){
            if(!used[n]) nums.push_back(n);
        }
    }
    else{
        for (int n = 2; n <= 8; n += 2){
            if (!used[n]) nums.push_back(n);
        }
    }
    return nums;
}

// ==================== NumMinimaxPlayer ====================

NumMinimaxPlayer::NumMinimaxPlayer(string name, char symbol) : bgf::Player<char>( std::move(name), symbol, bgf::PlayerType::AI) {}

char NumMinimaxPlayer::opponent_symbol() const{
    return (this->symbol == 'X' ? 'O' : 'X');
}

int NumMinimaxPlayer::evaluate(bgf::Board<char>& b, char me, char opp) const {
    int score = 0;
    for(int i = 0; i < 8; ++i){
        int sum = 0, count = 0;
        int myPieces = 0, oppPieces = 0;
        for(int j = 0; j < 3; ++j){
            char c = b.get_cell(lines[i][j][0], lines[i][j][1]);
            if(c != ' '){
                sum += (c - '0');
                count++;
                if(this->symbol == 'X'){
                    if((c - '0') % 2 != 0) myPieces++;
                    else oppPieces++;
                }
                else{
                    if((c - '0') % 2 == 0) myPieces++;
                    else oppPieces++;
                }
            }
        }
        if(count == 2){
            int needed = 15 - sum;
            if(needed >= 1 && needed <= 9){
                if(myPieces == 2 && (needed % 2 != 0) == (this->symbol == 'X')) score += 10;
                else if (oppPieces == 2 && (needed % 2 != 0) == (opponent_symbol() == 'X')) score -= 10;
            }
        }
    }
    return score;
}

int NumMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha, int beta, bool maximizing) const{
    bgf::Player<char> me ("Me" , this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp ( "Opponent" , opponent_symbol(), bgf::PlayerType::HUMAN);

    bool someoneWon = b.is_win(me);
    if(someoneWon){
        return maximizing ? -(winScore - depth) : (winScore - depth);
    }
    if(b.is_draw(me)) return 0;
    if(depth >= maxDepth) return evaluate(b, this->symbol, opponent_symbol());

    if(maximizing){
        int best = numeric_limits<int>::min();
        vector<bgf::Move<char>> moves = b.get_valid_moves(this->symbol);
        for(const bgf::Move<char>& m : moves){
            b.update_board(m);
            best = max(best, minimax(b, depth + 1, alpha, beta, false));
            b.undo_move(m);
            alpha = max(alpha, best);
            if(beta <= alpha) break;
        }
        return best;
    }
    else{
        int best = numeric_limits<int>::max();
        vector<bgf::Move<char>> moves = b.get_valid_moves(opponent_symbol());
        for(const bgf::Move<char>& m : moves){
            b.update_board(m);
            best = min(best, minimax(b, depth + 1, alpha, beta, true));
            b.undo_move(m);
            beta = min(beta , best);
            if(beta <= alpha) break;
        }
        return best;
    }
}

optional<bgf::Move<char>> NumMinimaxPlayer::choose_move(){
    const bgf::Board<char>* board = this->get_board_ptr();
    if(!board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if(!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if(candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move;

    for (const bgf::Move<char>& move : candidates){
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, numeric_limits<int>::min() + 1, numeric_limits<int>::max() - 1, false);
        sim_board->undo_move(move);

        if(!best_move || score > best_score){
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== NumConsoleUI ====================

NumConsoleUI::NumConsoleUI() : bgf::ConsoleUI<char>(3) {}

shared_ptr<bgf::Player<char>> NumConsoleUI::create_player(const string& label, char symbol){
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if(type == bgf::PlayerType::RANDOM){
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
    else if(type == bgf::PlayerType::AI){
        return make_shared<NumMinimaxPlayer>(name, symbol);
    }
    else{
        return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

array< shared_ptr<bgf::Player<char>>, 2> NumConsoleUI::setup_players() {
    return {create_player("PLayer X (Odds)", 'X'),create_player("Player O (Evens)", 'O')};
}

optional<bgf::Move<char>> NumConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y, num;
    vector<int> available_numbers;

    const NumBoard* nb = dynamic_cast<const NumBoard*>(player.get_board_ptr());
    if(nb){
        available_numbers = nb->get_available_numbers(player.get_symbol());
    }

    while(true){
        cout << "\nAvailable numbers for " << player.get_name() << ":";
        for(int n : available_numbers) {
            cout << n << " ";
        }
        cout << "\n" << player.get_name() << "(" << player.get_symbol()
             << "), enter row, col, and number : ";

        if (!(cin >> x >> y >> num)) {
            if (cin.eof()) exit(0);
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if(x >= 0 && x <= 2 && y >= 0 && y <= 2 && find(available_numbers.begin(), available_numbers.end(), num) != available_numbers.end()){
            break;
        }
        cout << "Invalid input or number not available. Try again.\n";
    }
    return bgf::Move<char>(x, y, '0' + num);
}