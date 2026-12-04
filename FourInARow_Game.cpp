#include "FourInARow_Game.h"
#include <iostream>
#include <limits>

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

    if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI)
      return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol,
                                               bgf::PlayerType::HUMAN);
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
    std::cout << "Pick a column between 0 and 6: ";
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  }

  int row = 5;
  while (row >= 0 && boardPtr->get_cell(row, col) != BLANK)
    --row;

  if (row < 0) {
    std::cout << "Column full. Try another.\n";
    return std::nullopt;
  }

  return bgf::Move<char>(row, col, player.get_symbol());
}

void FourInARowConsoleUI::display_board_matrix(
    const std::vector<std::vector<char>> &matrix) const {
  bgf::ConsoleUI<char>::display_board_matrix(matrix);
}
