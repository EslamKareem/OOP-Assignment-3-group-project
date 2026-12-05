#include "InfinityBoard.h"
#include "BoardGame_Framework.h"
using namespace std;

const int lines[8][3][2] = {
    {{0,0},{0,1},{0,2}},{{1,0},{1,1},{1,2}},{{2,0},{2,1},{2,2}},
    {{0,0},{1,0},{2,0}},{{0,1},{1,1},{2,1}},{{0,2},{1,2},{2,2}},
    {{0,0},{1,1},{2,2}},{{0,2},{1,1},{2,0}}
};

// ==================== InfinityBoard ====================

InfinityBoard::InfinityBoard() : bgf::Board<char>(3, 3, blank) {}

bool InfinityBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();

    if(!in_bounds(x, y) || board[x][y] != blank) return false;

    //if we have 6 active marks, the oldest vanishes before placing 
    // a new one
    if(active_moves.size() >= maxActiveMarks){
        bgf::Move<char> oldest = active_moves.front();
        active_moves.pop_front();
        board[oldest.get_x()][oldest.get_y()] = blank;
        removed_moves.push_back(oldest);
    }

    board[x][y] = move.get_symbol();
    active_moves.push_back(move);
    ++n_moves;
    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();

    if(!in_bounds(x, y) || board[x][y] == blank) return false;
    board[x][y] = blank;
    active_moves.pop_back();
    --n_moves;

    //restore the oldest mark 
    if(!removed_moves.empty()){
        bgf::Move<char> restored = removed_moves.back();
        removed_moves.pop_back();
        board[restored.get_x()][restored.get_y()] = restored.get_symbol();
        active_moves.push_front(restored);
    }

    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char> &player) const{
    char s = player.get_symbol();

    for(int i = 0; i < 8; ++i){
        bool full = true;
        for(int j = 0; j < 3; ++j){
            char c = board[lines[i][j][0]][lines[i][j][1]];
            if(c != s){
                full = false;
                break;
            }
        }
        if(full) return true;
    }
    return false;
}

//bcs the game is infinite, there is no draws
bool InfinityBoard::is_draw(const bgf::Player<char> &player) const{
    return false;
}

unique_ptr<bgf::Board<char>> InfinityBoard::clone() const{
    return make_unique<InfinityBoard>(*this);
}

vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const{
    vector<bgf::Move<char>> moves;
    for(int i = 0; i < 3; ++i){
        for( int j = 0; j < 3; ++j){
            if(board[i][j] == blank){
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// ==================== InfinityMinimaxPlayer ====================

InfinityMinimaxPlayer::InfinityMinimaxPlayer(string name, char symbol) : bgf::Player<char>( std::move(name), symbol, bgf::PlayerType::AI) {}

char InfinityMinimaxPlayer::opponent_symbol() const{
    return (this->symbol == 'X' ? 'O' : 'X');
}

int InfinityMinimaxPlayer::evaluate(bgf::Board<char>& b, char me, char opp) const {
    int score = 0;
    for(int i = 0; i < 8; ++i){
        int myPieces = 0, oppPieces = 0;
        for(int j = 0; j < 3; ++j){
            char c = b.get_cell(lines[i][j][0], lines[i][j][1]);

            if(c != ' '){
                if(c == me) myPieces++;
                else if (c == opp) oppPieces++;
                 ;
            }
        }

        if(oppPieces == 0){
            if(myPieces == 1) score += 1;
            else if (myPieces == 2) score += 10;
            else if (myPieces == 3) score += 100;
        }
        else if (myPieces == 0) {
            if(oppPieces == 1) score -= 1;
            else if (oppPieces == 2) score -= 10;
            else if (oppPieces == 3) score -= 100;
        }
    }
    return score;
}

int InfinityMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha, int beta, bool maximizing) const{
    bgf::Player<char> me ("Me" , this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp ( "Opponent" , opponent_symbol(), bgf::PlayerType::HUMAN);

    if(b.is_win(me)) return winScore - depth;
    if(b.is_win(opp)) return -(winScore - depth);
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

optional<bgf::Move<char>> InfinityMinimaxPlayer::choose_move(){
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

// ==================== InfinityConsoleUI ====================

InfinityConsoleUI::InfinityConsoleUI() : bgf::ConsoleUI<char>(3) {}

shared_ptr<bgf::Player<char>> InfinityConsoleUI::create_player(const string& label, char symbol){
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if(type == bgf::PlayerType::RANDOM){
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
    else if(type == bgf::PlayerType::AI){
        return make_shared<InfinityMinimaxPlayer>(name, symbol);
    }
    else{
        return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

array< shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    return {create_player("PLayer 1", 'X'),create_player("Player 2", 'O')};
}

optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0 to 2): ";

    while(!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2){
        if(cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input or number not available. Try again.\n";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}