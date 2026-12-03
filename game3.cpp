#include "BoardGame_Framework.h"
#include "game3.h"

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
    for(int r = 0; r < size; r++){
        for(int c = 0; c<size; c++){
            if(board[r][c] != s) continue;
            for(auto& d : dirs){
                int dr = d[0], dc = d[1];
                int er = r + dr * (winLen - 1);
                int ec = c + dr * (winLen - 1);
                if(er < 0 || er >= size || ec < 0 || ec >= size) continue;
                bool ok = true;
                for (int k =1; k < winLen; k++){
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
    for(int i = 0; i < size; i++){
        for( int j = 0; j < size; j++){
            if (board[i][j] == blank) moves.emplace_back(i, j, symbol);
        }
    }
    return moves;
}

