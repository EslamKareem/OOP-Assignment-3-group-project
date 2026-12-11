#include "BoardGame_Framework.h"
#include <ios>
#include <limits>
#include <memory>
#include <optional>
#include "FiveBoard.h"
using namespace std;

// ==================== FiveBoard ====================

FiveBoard::FiveBoard() : bgf::Board<char>(size, size, blank) {}

char FiveBoard::get_opponent_symbol(char sym) const{
    return (sym == 'X') ? 'O' : 'X';
}

bool FiveBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    if(!in_bounds(x, y) || board[x][y] != blank) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FiveBoard::undo_move(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    if(!in_bounds(x, y) || board[x][y] == blank) return false;

    board[x][y] = blank;
    --n_moves;
    return true;
}

int FiveBoard::count_sequences(char symbol) const{
    int count = 0;
    //Horizontal
    for(int r = 0; r < size; ++r){
        for(int c = 0; c <= size - 3; ++c){
            if (board[r][c] == symbol && board[r][c+1] == symbol && board[r][c+2] == symbol){
                count++;
            }
        }
    }

    //Vertical
    for(int c = 0; c < size; ++c){
        for(int r = 0; r <= size - 3; ++r){
            if(board[r][c] == symbol && board[r+1][c] == symbol && board[r+2][c] == symbol){
                count++;
            }
        }
    }

    //Diagonal (From Left to Right)
    for(int r = 0; r <= size - 3; ++r){
        for(int c = 0; c <= size - 3; ++c){
            if(board[r][c] == symbol && board[r+1][c+1] == symbol && board[r+2][c+2] == symbol){
                count++;
            }
        }
    }

    //Diagonal (From Right to Left)
    for(int r = 0; r <= size - 3; ++r){
        for(int c = 2; c < size; ++c){
            if(board[r][c] == symbol && board[r+1][c-1] == symbol && board[r+2][c-2] == symbol){
                count++;
            }
        }
    }
    return count;
}

bool FiveBoard::is_win(const bgf::Player<char> &player) const{
    if(n_moves < maxMoves) return false;
    return count_sequences(player.get_symbol()) > count_sequences(get_opponent_symbol(player.get_symbol()));
}

bool FiveBoard::is_lose(const bgf::Player<char>& player) const {
    if(n_moves < maxMoves) return false;
    return count_sequences(player.get_symbol()) < count_sequences(get_opponent_symbol(player.get_symbol()));
}

bool FiveBoard::is_draw(const bgf::Player<char> &player) const{
    if(n_moves < maxMoves) return false;
    return count_sequences(player.get_symbol()) == count_sequences(get_opponent_symbol(player.get_symbol()));
}

unique_ptr<bgf::Board<char>> FiveBoard::clone() const{
    return make_unique<FiveBoard>(*this);
}

vector<bgf::Move<char>> FiveBoard::get_valid_moves(char symbol) const{
    vector<bgf::Move<char>> moves;
    for(int i = 0; i < size; ++i){
        for( int j = 0; j < size; ++j){
            if (board[i][j] == blank) moves.push_back(bgf::Move<char>(i, j, symbol));
        }
    }
    return moves;
}

// ==================== FiveMinimaxPlayer ====================

FiveMinimaxPlayer::FiveMinimaxPlayer(string name, char symbol) : bgf::Player<char>( std::move(name), symbol, bgf::PlayerType::AI) {}

char FiveMinimaxPlayer::opponent_symbol() const{
    return (this->symbol == 'X' ? 'O' : 'X');
}

int FiveMinimaxPlayer::evaluate(bgf::Board<char> &b) const{
    const FiveBoard* fb = dynamic_cast<const FiveBoard*>(&b);
    if(!fb) return 0;

    int myscore = fb->count_sequences(this->symbol);
    int oppscore = fb->count_sequences(opponent_symbol());

    return (myscore - oppscore) * 100;
}

int FiveMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha, int beta, bool maximizing) const{
    if(b.get_n_moves() >= 24){
        return evaluate(b);
    }

    if(depth >= maxDepth){
        return evaluate(b);
    }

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

// ==================== FiveConsoleUI ====================

FiveConsoleUI::FiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

array< shared_ptr<bgf::Player<char>>, 2> FiveConsoleUI::setup_players(){
    string name1 = prompt_player_name("Player 1");
    bgf::PlayerType type1 = prompt_player_type("Player 1");
    shared_ptr<bgf::Player<char>> p1;

    if(type1 == bgf::PlayerType::RANDOM){
         p1 = make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    }
    else if(type1 == bgf::PlayerType::AI){
        p1 = make_shared<FiveMinimaxPlayer>(name1, 'X');
    }
    else{
        p1 = make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    }

    string name2 = prompt_player_name("Player 2");
    bgf::PlayerType type2 = prompt_player_type("Player 2");
    shared_ptr<bgf::Player<char>> p2;

    if(type2 == bgf::PlayerType::RANDOM){
         p2 = make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    }
    else if(type2 == bgf::PlayerType::AI){
        p2 = make_shared<FiveMinimaxPlayer>(name2, 'O');
    }
    else{
        p2 = make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
    }
    return {p1 , p2};
}

optional<bgf::Move<char>> FiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    const FiveBoard* fb = dynamic_cast<const FiveBoard*>(player.get_board_ptr());
    if(fb){
        cout << "\n[Score] X: " << fb->count_sequences('X') << " | O: "<< fb->count_sequences('O') << "\n";
    }

    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0 to 4): ";

    while(!(cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4){
        if(cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input or number not available. Try again.\n";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}