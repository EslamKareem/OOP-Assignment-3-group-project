#include "FourInARow_Game.h"
#include "BoardGame_Framework.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, BLANK) {}

bool FourInARowBoard::update_board(const bgf::Move<char> &move) {
  int col = move.get_y();
  char symbol = move.get_symbol();

  if (col < 0 || col >= 7)
    return false;
  if (get_cell(0, col) != BLANK)
    return false;

  int row = 5;
  while (row >= 0 && get_cell(row, col) != BLANK)
    --row;

  if (row < 0)
    return false;

  board[row][col] = symbol;
  ++n_moves;
  return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char> &move) {
  int x = move.get_x();
  int y = move.get_y();

  if (!in_bounds(x, y) || get_cell(x, y) == BLANK)
    return false;
  board[x][y] = BLANK;
  --n_moves;
  return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char> &player) const {
  char s = player.get_symbol();

  for (int r = 0; r < 6; ++r)
    for (int c = 0; c <= 3; ++c)
      if (get_cell(r, c) == s && get_cell(r, c + 1) == s &&
          get_cell(r, c + 2) == s && get_cell(r, c + 3) == s)
        return true;

  for (int r = 0; r <= 2; ++r)
    for (int c = 0; c < 7; ++c)
      if (get_cell(r, c) == s && get_cell(r + 1, c) == s &&
          get_cell(r + 2, c) == s && get_cell(r + 3, c) == s)
        return true;

  for (int r = 0; r <= 2; ++r)
    for (int c = 0; c <= 3; ++c)
      if (get_cell(r, c) == s && get_cell(r + 1, c + 1) == s &&
          get_cell(r + 2, c + 2) == s && get_cell(r + 3, c + 3) == s)
        return true;

  for (int r = 3; r < 6; ++r)
    for (int c = 0; c <= 3; ++c)
      if (get_cell(r, c) == s && get_cell(r - 1, c + 1) == s &&
          get_cell(r - 2, c + 2) == s && get_cell(r - 3, c + 3) == s)
        return true;

  return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char> & /*player*/) const {
  return n_moves == 42;
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
  return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>>
FourInARowBoard::get_valid_moves(char symbol) const {
  std::vector<bgf::Move<char>> moves;
  moves.reserve(7);

  for (int c = 0; c < 7; ++c) {
    if (get_cell(0, c) == BLANK) {
      int row = 5;
      while (row >= 0 && get_cell(row, c) != BLANK)
        --row;
      moves.emplace_back(row, c, symbol);
    }
  }
  return moves;
}

// ==================== FourInARowMinimaxPlayer ====================

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(string name, char symbol) : bgf::Player<char>( std::move(name), symbol, bgf::PlayerType::AI) {}

char FourInARowMinimaxPlayer::opponent_symbol() const{
    // The opponent is the other marker on this board ('X' <-> 'O').
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourInARowMinimaxPlayer::evaluate(bgf::Board<char>& b, char me, char opp) const {
    const FourInARowBoard* fb = dynamic_cast<const FourInARowBoard*>(&b);
    if(!fb) return 0;

    auto score_line = [&](string& line) {
        int meCount = count(line.begin(), line.end(), me);
        int oppCount = count(line.begin(), line.end(), opp);
        int blanks = count(line.begin(), line.end(), ' '); 
        int score = 0;
        if (meCount == 4) score += 100;
        else if (meCount == 3 && blanks == 1) score += 10;
        else if (meCount == 2 && blanks == 2) score += 2;
        if (oppCount == 3 && blanks == 1) score -= 10;
        else if (oppCount == 2 && blanks == 2) score -= 2;
        return score;
    };

    int total = 0;

    // Horizontal
    for (int r = 0; r < 6; ++r)
        for (int c = 0; c < 4; ++c) {
            string line;
            line += fb->get_cell(r,c);
            line += fb->get_cell(r,c+1);
            line += fb->get_cell(r,c+2);
            line += fb->get_cell(r,c+3);
            total += score_line(line);
        }

    // Vertical
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 7; ++c) {
            string line;
            line += fb->get_cell(r,c);
            line += fb->get_cell(r+1,c);
            line += fb->get_cell(r+2,c);
            line += fb->get_cell(r+3,c);
            total += score_line(line);
        }

    // Diagonal down‑right
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c) {
            string line;
            line += fb->get_cell(r,c);
            line += fb->get_cell(r+1,c+1);
            line += fb->get_cell(r+2,c+2);
            line += fb->get_cell(r+3,c+3);
            total += score_line(line);
        }

    // Diagonal up‑right
    for (int r = 3; r < 6; ++r)
        for (int c = 0; c < 4; ++c) {
            string line;
            line += fb->get_cell(r,c);
            line += fb->get_cell(r-1,c+1);
            line += fb->get_cell(r-2,c+2);
            line += fb->get_cell(r-3,c+3);
            total += score_line(line);
        }

    return total;
}

int FourInARowMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha, int beta, bool maximizing) const{
    bgf::Player<char> me ("Me" , this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp ( "Opponent" , opponent_symbol(), bgf::PlayerType::AI);

    if(b.is_win(me)) return (winScore - depth);
    if(b.is_win(opp)) return -(winScore - depth);
    if(b.is_draw(me)) return 0;
    if(depth >= maxDepth){
        int score = evaluate(b, this->symbol, opponent_symbol());
        return score;
    }

    const FourInARowBoard* wb = dynamic_cast<const FourInARowBoard*>(&b);

    if(maximizing){
        int best = numeric_limits<int>::min();
        vector<bgf::Move<char>> moves = wb->get_valid_moves(this->symbol);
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
        vector<bgf::Move<char>> moves = wb->get_valid_moves(opponent_symbol());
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

optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move(){
    const bgf::Board<char>* board = this->get_board_ptr();
    if(!board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if(!sim_board) return nullopt;

    FourInARowBoard* fb = dynamic_cast<FourInARowBoard*>(sim_board.get());
    if (!fb) return nullopt;

    vector<bgf::Move<char>> moves = fb->get_valid_moves(this->symbol);
    if(moves.empty()) return nullopt;

    int bestScore = numeric_limits<int>::min();
    bgf::Move<char> bestMove = moves[0];

    for(const bgf::Move<char>& m : moves){
        fb->update_board(m);
        int score = minimax(*sim_board, 0, numeric_limits<int>::min(),
                            numeric_limits<int>::max(), false);
        fb->undo_move(m);

        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
        }
    }
    return bestMove;
}
// it's 8:00 am and i didn`t sleep yet, you have to know that i hate this game
// and coding and everything related to it, so please don`t ask me to explain
// this code, i will not do it, in the beging of the day it was me and allah now
// what is it but now only allah know because am more than fucking drunk 🫠
FourInARowConsoleUI::FourInARowConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourInARowConsoleUI::setup_players() {
  auto make_locked = [this](const std::string &label,
                            char symbol) -> std::shared_ptr<bgf::Player<char>> {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if(type == bgf::PlayerType::AI) return make_shared<FourInARowMinimaxPlayer>(name, symbol);
    if(type == bgf::PlayerType::RANDOM) return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
  };

  return {make_locked("Player X", 'X'), make_locked("Player O", 'O')};
}

std::optional<bgf::Move<char>>
FourInARowConsoleUI::get_human_move(const bgf::Player<char> &player) {
  int col;
  std::cout << "\n"
            << player.get_name() << " (" << player.get_symbol()
            << "), enter column (0 to 6): ";

  while (!(std::cin >> col) || col < 0 || col > 6) {
    if (std::cin.eof()) exit(0);
    std::cout << "Pick a column between 0 and 6: ";
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  }

  return bgf::Move<char>(0, col, player.get_symbol());
}

void FourInARowConsoleUI::display_board_matrix(
    const std::vector<std::vector<char>> &matrix) const {
  bgf::ConsoleUI<char>::display_board_matrix(matrix);
}
