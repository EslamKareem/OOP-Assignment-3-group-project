#pragma once

#include "BoardGame_Framework.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>

namespace game8 {

    using namespace bgf;

    class PyramidBoard : public Board<char> {
    public:
        static constexpr char EMPTY = ' ';
        static constexpr char INVALID = '#';
        static constexpr int TOTAL_CELLS = 9;

        PyramidBoard() : Board<char>(3, 5, INVALID) {
            for (int r = 0; r < 3; ++r)
                for (int c = 2 - r; c <= 2 + r; ++c)
                    board[r][c] = EMPTY;
        }

        bool is_playable(int x, int y) const {
            return in_bounds(x, y) && board[x][y] != INVALID;
        }

        bool update_board(const Move<char>& move) override {
            int x = move.get_x(), y = move.get_y();
            if (!is_playable(x, y) || board[x][y] != EMPTY) return false;
            board[x][y] = static_cast<char>(std::toupper(move.get_symbol()));
            ++n_moves;
            return true;
        }

        bool undo_move(const Move<char>& move) override {
            int x = move.get_x(), y = move.get_y();
            if (!is_playable(x, y) || board[x][y] == EMPTY) return false;
            board[x][y] = EMPTY;
            --n_moves;
            return true;
        }

        bool has_three(char symbol) const {
            static const int LINES[7][3][2] = {
                {{1, 1}, {1, 2}, {1, 3}},
                {{2, 0}, {2, 1}, {2, 2}},
                {{2, 1}, {2, 2}, {2, 3}},
                {{2, 2}, {2, 3}, {2, 4}},
                {{0, 2}, {1, 2}, {2, 2}},
                {{0, 2}, {1, 1}, {2, 0}},
                {{0, 2}, {1, 3}, {2, 4}}
            };
            symbol = static_cast<char>(std::toupper(symbol));
            for (const auto& line : LINES) {
                bool all = true;
                for (const auto& cell : line)
                    if (board[cell[0]][cell[1]] != symbol) { all = false; break; }
                if (all) return true;
            }
            return false;
        }

        bool is_win(const Player<char>& player) const override {
            return has_three(player.get_symbol());
        }

        bool is_draw(const Player<char>& player) const override {
            return n_moves == TOTAL_CELLS && !is_win(player);
        }

        std::unique_ptr<Board<char>> clone() const override {
            return std::make_unique<PyramidBoard>(*this);
        }

        std::vector<Move<char>> get_valid_moves(char symbol) const override {
            std::vector<Move<char>> moves;
            for (int r = 0; r < rows; ++r)
                for (int c = 0; c < columns; ++c)
                    if (board[r][c] == EMPTY)
                        moves.emplace_back(r, c, symbol);
            return moves;
        }

        std::vector<std::vector<char>> get_display_matrix() const override {
            auto m = board;
            for (auto& row : m)
                for (auto& cell : row) {
                    if (cell == INVALID) cell = ' ';
                    else if (cell == EMPTY) cell = '-';
                }
            return m;
        }
    };

    class PyramidAIPlayer : public Player<char> {
    public:
        PyramidAIPlayer(std::string name, char symbol)
            : Player<char>(name, symbol, PlayerType::AI) {}

        std::optional<Move<char>> choose_move() override {
            auto* real = dynamic_cast<const PyramidBoard*>(boardPtr);
            if (!real) return std::nullopt;

            PyramidBoard sim(*real);
            char me = static_cast<char>(std::toupper(symbol));
            char opp = (me == 'X') ? 'O' : 'X';

            int best_score = std::numeric_limits<int>::min();
            std::optional<Move<char>> best_move;

            for (const auto& m : sim.get_valid_moves(me)) {
                sim.update_board(m);
                int score = minimax(sim, false, me, opp, 1);
                sim.undo_move(m);
                if (score > best_score) {
                    best_score = score;
                    best_move = m;
                }
            }
            return best_move;
        }

    private:
        static int minimax(PyramidBoard& b, bool my_turn, char me, char opp, int depth) {
            if (b.has_three(me)) return 10 - depth;
            if (b.has_three(opp)) return depth - 10;
            if (b.get_n_moves() == PyramidBoard::TOTAL_CELLS) return 0;

            char cur = my_turn ? me : opp;
            int best = my_turn ? -1000 : 1000;

            for (const auto& m : b.get_valid_moves(cur)) {
                b.update_board(m);
                int score = minimax(b, !my_turn, me, opp, depth + 1);
                b.undo_move(m);
                best = my_turn ? std::max(best, score) : std::min(best, score);
            }
            return best;
        }
    };

    class PyramidUI : public ConsoleUI<char> {
    public:
        PyramidUI() : ConsoleUI<char>(2) {}

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override {
            std::array<std::shared_ptr<Player<char>>, 2> players;
            const char symbols[2] = { 'X', 'O' };
            const std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

            for (int i = 0; i < 2; ++i) {
                std::string name = prompt_player_name(labels[i]);
                PlayerType type = prompt_player_type(labels[i]);

                if (type == PlayerType::RANDOM)
                    players[i] = std::make_shared<RandomPlayer<char>>(name, symbols[i]);
                else if (type == PlayerType::AI)
                    players[i] = std::make_shared<PyramidAIPlayer>(name, symbols[i]);
                else
                    players[i] = std::make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
            }
            return players;
        }

        std::optional<Move<char>> get_human_move(const Player<char>& player) override {
            std::cout << player.get_name() << " (" << player.get_symbol()
                      << "), enter row and column: ";
            int x, y;
            if (!(std::cin >> x >> y)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                return std::nullopt;
            }
            return Move<char>(x, y, player.get_symbol());
        }
    };

    inline void run_game8() {
        std::cout << "=== Pyramid Tic-Tac-Toe ===\n";
        auto board = std::make_shared<PyramidBoard>();
        auto ui = std::make_shared<PyramidUI>();
        auto players = ui->setup_players();

        GameEngine<char> engine(board, players, ui);
        engine.run();
    }

}

