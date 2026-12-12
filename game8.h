#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace game8 {

    using namespace bgf;

    class PyramidBoard : public Board<char> {
    public:
        static constexpr char EMPTY = ' ';
        static constexpr char INVALID = '#';
        static constexpr int TOTAL_CELLS = 9;

        PyramidBoard();

        bool is_playable(int x, int y) const;
        bool has_three(char symbol) const;

        bool update_board(const Move<char>& move) override;
        bool undo_move(const Move<char>& move) override;
        bool is_win(const Player<char>& player) const override;
        bool is_draw(const Player<char>& player) const override;

        std::unique_ptr<Board<char>> clone() const override;
        std::vector<Move<char>> get_valid_moves(char symbol) const override;
        std::vector<std::vector<char>> get_display_matrix() const override;
    };

    class PyramidAIPlayer : public Player<char> {
    public:
        PyramidAIPlayer(std::string name, char symbol);

        std::optional<Move<char>> choose_move() override;

    private:
        static int minimax(PyramidBoard& b, bool my_turn, char me, char opp, int depth);
    };

    class PyramidUI : public ConsoleUI<char> {
    public:
        PyramidUI();

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
        std::optional<Move<char>> get_human_move(const Player<char>& player) override;
    };

    void run_game8();
}

