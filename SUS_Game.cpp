#include "SUS_Game.h"
#include <iostream>
#include <limits>
#include <algorithm>
#include <cstdlib>
SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus() const {
    int count = 0;

    for (int x = 0; x < rows; ++x)
        if (board[x][0] == 'S' && board[x][1] == 'U' && board[x][2] == 'S')
            ++count;

    for (int y = 0; y < 3; ++y)
        if (board[0][y] == 'S' && board[1][y] == 'U' && board[2][y] == 'S')
            ++count;

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S')
        ++count;
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S')
        ++count;

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    int before = count_sus();

    board[x][y] = symbol;
    ++n_moves;

    int after = count_sus();
    int gained = after - before;

    if (symbol == 'S')
        score_S += gained;
    else if (symbol == 'U')
        score_U += gained;

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
        return false;

    char symbol = board[x][y];
    int before = count_sus();
    board[x][y] = BLANK;
    --n_moves;
    int after = count_sus();
    int lost = before - after;

    if (symbol == 'S')
        score_S -= lost;
    else if (symbol == 'U')
        score_U -= lost;

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 9) return false;
    char sym = player.get_symbol();
    char opp = (sym == 'S') ? 'U' : 'S';
    return get_score(sym) > get_score(opp);
}

bool SUSBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == 9 && score_S == score_U;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int x = 0; x < rows; ++x)
        for (int y = 0; y < columns; ++y)
            if (board[x][y] == BLANK)
                moves.emplace_back(x, y, symbol);
    return moves;
}

int SUSBoard::get_score(char symbol) const {
    if (symbol == 'S') return score_S;
    if (symbol == 'U') return score_U;
    return 0;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char SUSMinimaxPlayer::opponent_symbol() const {
  return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::evaluate(bgf::Board<char> &b) const {
  const SUSBoard *sb = dynamic_cast<const SUSBoard *>(&b);
  if (!sb) return 0;
  return sb->get_score(this->symbol) - sb->get_score(opponent_symbol());
}

int SUSMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha,
                              int beta, bool maximizing) const {
  // After all nine cells are filled the score difference is exact, so
  // there is nothing left to estimate.
  if (b.get_n_moves() == 9 || depth >= maxDepth) return evaluate(b);

  const SUSBoard *sb = dynamic_cast<const SUSBoard *>(&b);
  if (!sb) return evaluate(b);

  if (maximizing) {
    int best = -inf;
    std::vector<bgf::Move<char>> moves = sb->get_valid_moves(this->symbol);
    for (const bgf::Move<char> &m : moves) {
      b.update_board(m);
      best = std::max(best, minimax(b, depth + 1, alpha, beta, false));
      b.undo_move(m);
      alpha = std::max(alpha, best);
      if (beta <= alpha) break;
    }
    return best;
  }

  int best = inf;
  std::vector<bgf::Move<char>> moves = sb->get_valid_moves(opponent_symbol());
  for (const bgf::Move<char> &m : moves) {
    b.update_board(m);
    best = std::min(best, minimax(b, depth + 1, alpha, beta, true));
    b.undo_move(m);
    beta = std::min(beta, best);
    if (beta <= alpha) break;
  }
  return best;
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
  const bgf::Board<char> *board = this->get_board_ptr();
  if (!board) return std::nullopt;

  std::unique_ptr<bgf::Board<char>> sim = board->clone();
  if (!sim) return std::nullopt;

  SUSBoard *sb = dynamic_cast<SUSBoard *>(sim.get());
  if (!sb) return std::nullopt;

  std::vector<bgf::Move<char>> moves = sb->get_valid_moves(this->symbol);
  if (moves.empty()) return std::nullopt;

  int bestScore = -inf;
  bgf::Move<char> bestMove = moves[0];

  for (const bgf::Move<char> &m : moves) {
    sb->update_board(m);
    int score = minimax(*sim, 1, -inf, inf, false);
    sb->undo_move(m);

    if (score > bestScore) {
      bestScore = score;
      bestMove = m;
    }
  }
  return bestMove;
}

SUSConsoleUI::SUSConsoleUI() : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto make_locked = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI)
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        make_locked("Player S", 'S'),
        make_locked("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        if (std::cin.eof()) exit(0);
        std::cout << "Please enter two numbers between 0 and 2: ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    if (boardPtr) {
        std::cout << "Scores -> S: " << boardPtr->get_score('S')
                  << " | U: " << boardPtr->get_score('U') << "\n";
    }
}

void SUSConsoleUI::display_final_scores(const SUSBoard& board) const {
    int s = board.get_score('S');
    int u = board.get_score('U');

    std::cout << "\nFinal Scores:\n";
    std::cout << "Player S: " << s << "\n";
    std::cout << "Player U: " << u << "\n";

    if (s > u)
        std::cout << "Player S wins!\n";
    else if (u > s)
        std::cout << "Player U wins!\n";
    else
        std::cout << "It's a draw!\n";
}
