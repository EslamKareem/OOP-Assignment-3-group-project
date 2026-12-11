#include "WordBoard.h"
#include "BoardGame_Framework.h"
#include <cctype>
#include <cstddef>
#include <fstream>
#include <limits>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

const int lines[8][3][2] = {
    {{0,0},{0,1},{0,2}},{{1,0},{1,1},{1,2}},{{2,0},{2,1},{2,2}},
    {{0,0},{1,0},{2,0}},{{0,1},{1,1},{2,1}},{{0,2},{1,2},{2,2}},
    {{0,0},{1,1},{2,2}},{{0,2},{1,1},{2,0}}
};

// ==================== WordBoard ====================

WordBoard::WordBoard() : bgf::Board<char>(3, 3, blank) {
    ifstream file("dic.txt");
    string word;
    if(file.is_open()){
        while (file >> word) {
            if (word.length()== 3) {
                for (size_t i = 0; i < word.length(); ++i) {
                    word[i] = toupper(word[i]);
                }
                dictionary.insert(word);
            }
        }
        file.close();
    }else{
        cout << "Warning: dic.txt is not found.\n";
    }
}

bool WordBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();

    if(!in_bounds(x, y) || board[x][y] != blank) return false;

    board[x][y] = toupper(move.get_symbol());
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();

    if(!in_bounds(x, y) || board[x][y] == blank) return false;
    board[x][y] = blank;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char> &player) const{
    for(int i = 0; i < 8; ++i){
        string word = "";
        for(int j = 0; j < 3; ++j){
            char c = board[lines[i][j][0]][lines[i][j][1]];
            word += c;
        }
        //check if the word has no blanks and exists in our dictionary
        if (word.length() == 3 && find(word.begin(), word.end(), ' ') == word.end()) {
            if(dictionary.count(word)) return true;
        }
    }
    return false;
}

bool WordBoard::is_draw(const bgf::Player<char> &player) const{
    return n_moves == 9 && !is_win(player);
}

unique_ptr<bgf::Board<char>>WordBoard::clone() const{
    return make_unique<WordBoard>(*this);
}

vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const{
    vector<bgf::Move<char>> moves;
    for(int i = 0; i < size; ++i){
        for( int j = 0; j < size; ++j){
            if (board[i][j] == blank) {
                moves.push_back(bgf::Move<char>(i,j, symbol));
            }
        }
    }
    return moves;
}

// ==================== WordMinimaxPlayer ====================

WordMinimaxPlayer::WordMinimaxPlayer(string name, char symbol) : bgf::Player<char>( std::move(name), symbol, bgf::PlayerType::AI) {}

char WordMinimaxPlayer::opponent_symbol() const{
    return 'Z'; //AI doesn't use symbols to win
}

int WordMinimaxPlayer::evaluate(bgf::Board<char>& b, char me, char opp) const {
    int score = 0;
    const WordBoard* wb = dynamic_cast<const WordBoard*>(&b);
    if(!wb) return 0;

    vector<bgf::Move<char>> moves = b.get_valid_moves('A');

    for(size_t i = 0; i < moves.size(); ++i){
        bgf::Move<char> m = moves[i];
        b.update_board(m);

        //check if this move completes a word
        bgf::Player<char> temp("", 'A', bgf::PlayerType::AI);
        if (b.is_win(temp)) {
            score += 100;
        }

        b.undo_move(m);
    }
    return score;
}

int WordMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha, int beta, bool maximizing) const{
    bgf::Player<char> me ("Me" , this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp ( "Opponent" , opponent_symbol(), bgf::PlayerType::AI);

    bool someoneWon = b.is_win(me);
    if(someoneWon){
        return maximizing ? -(winScore - depth) : (winScore - depth);
    }
    if(b.is_draw(me)) return 0;
    if(depth >= maxDepth) return evaluate(b, this->symbol, opponent_symbol());

    if(maximizing){
        int best = numeric_limits<int>::min();
        vector<bgf::Move<char>> moves = b.get_valid_moves('A');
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
        vector<bgf::Move<char>> moves = b.get_valid_moves('B');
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

optional<bgf::Move<char>> WordMinimaxPlayer::choose_move(){
    //For simplicity, AI will just pick the first valid word
    const bgf::Board<char>* board = this->get_board_ptr();
    if(!board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if(!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if(candidates.empty()) return nullopt;

    return candidates[0];
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

shared_ptr<bgf::Player<char>> WordConsoleUI::create_player(const string& label, char symbol){
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if(type == bgf::PlayerType::RANDOM){
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
    else if(type == bgf::PlayerType::AI){
        return make_shared<WordMinimaxPlayer>(name, symbol);
    }
    else{
        return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

array< shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    return {create_player("PLayer 1", 'A'),create_player("Player 2 ", 'B')};
}

optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    cout<< "\n" << player.get_name() <<", enter row, col, and a letter (e.g. 1 1 C): ";

    while(!(cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 || !isalpha(static_cast<unsigned char>(letter))){
        if(cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter row, col and a letter.\n";
    }
    letter = static_cast<char>(toupper(static_cast<unsigned char>(letter))); 
    return bgf::Move<char>(x, y, letter);
}