#include "BoardGame_Framework.h"
#include <limits>
#include <memory>
#include <optional>
#include "game3.h"
using namespace std;

// ==================== FiveBoard ====================

FiveBoard::FiveBoard() : bgf::Board<char>(size, size, blank) {}

bool FiveBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    if(!in_bounds(x, y) || board[x][y] != blank) return false;
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FiveBoard::undo_move(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    if(!in_bounds(x, y) || board[x][y] != blank) return false;
    board[x][y] = blank;
    --n_moves;
    return true;
}

bool FiveBoard::is_win(const bgf::Player<char> &player) const{
    char s = player.get_symbol();
    const int dirs[4][2] = {{0,1},{1,0}, {1,1}, {0,0}};
    for(int r = 0; r < size; ++r){
        for(int c = 0; c<size; ++c){
            if(board[r][c] != s) continue;
            for(auto& d : dirs){
                int dr = d[0], dc = d[1];
                int er = r + dr * (winLen - 1);
                int ec = c + dr * (winLen - 1);
                if(er < 0 || er >= size || ec < 0 || ec >= size) continue;
                bool ok = true;
                for (int k =1; k < winLen; ++k){
                    if (board[r + dr * k][c + dr * k] != s){
                        ok = false;
                        break;
                    }
                if (ok) return true;
                }
            }
        }
    }
    return false;
}

bool FiveBoard::is_draw(const bgf::Player<char> &player) const{
    return n_moves == size * size && !is_win(player);
}

unique_ptr<bgf::Board<char>> FiveBoard::clone() const{
    return make_unique<FiveBoard>(*this);
}

vector<bgf::Move<char>> FiveBoard::get_valid_moves(char symbol) const{
    vector<bgf::Move<char>> moves;
    moves.reserve(size * size - n_moves);
    for(int i = 0; i < size; ++i){
        for( int j = 0; j < size; ++j){
            if (board[i][j] == blank) moves.emplace_back(i, j, symbol);
        }
    }
    return moves;
}

// ==================== FiveMinimaxPlayer ====================

FiveMinimaxPlayer::FiveMinimaxPlayer(string name, char symbol) : bgf::Player<char>( std::move(name), symbol, bgf::PlayerType::AI) {}

char FiveMinimaxPlayer::opponent_symbol() const{
    return (this->symbol == 'X' ? 'O' : 'X');
}

int FiveMinimaxPlayer::evaluate(bgf::Board<char> &b, char me, char opp) const{
    int score = 0;
    const int dirs[4][2] = {{0,1},{1,0}, {1,1}, {0,0}};

    for(int r = 0; r < 5; ++r){
        for(int c = 0; c < 5; ++c){
            for(auto& d : dirs){
                int dr = d[0], dc = d[1];
                int er = r + dr * 3;
                int ec = c + dc * 3;
                if(er < 0 || er >= 5|| ec < 0 || ec >= 5) continue;
                int myC = 0, oppC = 0;
                for(int k = 0; k < 4; ++k){
                    char cell = b.get_cell(r + dr * k, c + dc * k);
                    if(cell == me) ++myC;
                    else if (cell == opp) ++oppC;
                }
                if(oppC == 0){
                    if (myC == 3) score += 50;
                    else if (myC == 2) score += 5;
                    else if (myC == 1) score += 1;
                }
                else if (myC == 0) { 
                    if (oppC == 3) score -= 50;
                    else if (oppC == 2) score -= 5;
                    else if (oppC == 1 ) score -= 1;
                }
            }
        }
    }
    return score;
}

int FiveMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha, int beta, bool maximizing) const{
    bgf::Player<char> me (this->name , this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp ( "Opponent" , opponent_symbol(), bgf::PlayerType::HUMAN);

    if(b.is_win(me)) return winScore - depth;
    if(b.is_win(opp)) return -(winScore - depth);
    if(b.is_draw(me)) return 0;
    if(depth >= maxDepth) return evaluate(b, this->symbol, opponent_symbol());

    if(maximizing){
        int best = numeric_limits<int>::min();
        for(const auto& move : b.get_valid_moves(this->symbol)){
            b.update_board(move);
            best = max(best, minimax(b, depth + 1, alpha, beta, false));
            b.undo_move(move);
            alpha = max(alpha, best);
            if(beta <= alpha) break;
        }
        return best;
    }
    else{
        int best = numeric_limits<int>::max();
        for(const auto& move : b.get_valid_moves(opponent_symbol())){
            b.update_board(move);
            best = max(best, minimax(b, depth + 1, alpha, beta, true));
            b.undo_move(move);
            beta = max(beta , best);
            if(beta <= alpha) break;
        }
        return best;
    }
}

optional<bgf::Move<char>> FiveMinimaxPlayer::choose_move(){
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


