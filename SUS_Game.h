#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
  static constexpr char BLANK = ' ';
  int score_S = 0;
  int score_U = 0;

  int count_sus() const;

public:
  SUSBoard();

  bool update_board(const bgf::Move<char> &move) override;
  bool undo_move(const bgf::Move<char> &move) override;
  bool is_win(const bgf::Player<char> &player) const override;
  bool is_draw(const bgf::Player<char> &player) const override;

  std::unique_ptr<bgf::Board<char>> clone() const override;
  std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

  int get_score(char sym) const;
};

class SUSMinimaxPlayer : public bgf::Player<char> {
private:
  static constexpr int maxDepth = 9;
  static constexpr int inf = 1000000;

  char opponent_symbol() const;
  int evaluate(bgf::Board<char> &b) const;
  int minimax(bgf::Board<char> &b, int depth, int alpha, int beta,
              bool maximizing) const;

public:
  SUSMinimaxPlayer(std::string name, char symbol);

  std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
  const SUSBoard *boardPtr = nullptr;

public:
  SUSConsoleUI();

  void set_board(const SUSBoard *b) { boardPtr = b; }

  std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
  std::optional<bgf::Move<char>>
  get_human_move(const bgf::Player<char> &player) override;
  void display_board_matrix(
      const std::vector<std::vector<char>> &matrix) const override;
  void display_final_scores(const SUSBoard &board) const;
};
