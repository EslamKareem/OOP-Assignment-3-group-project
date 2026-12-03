#include "game7.h"
#include "BoardGame_Framework.h"
#include <cstdlib>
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



             