
#pragma once
#include <array>
#include <memory>
#include <optional>
#include <string>
#include "BoardGame_Framework.h"
#include <vector>
#include <utility>

class DiamondBoard : public bgf::Board<char>
{

private:
    static constexpr char BLANK = ' ';

    bool is_valid_cell(int x, int y) const;

    // Get all complete lines of a specific length and direction
    std::vector<std::vector<std::pair<int, int>>>
    get_lines(char symbol, int length, int dx, int dy) const;

    // Check the winning condition
    bool has_winning_pattern(char symbol) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;

    bool is_win(const bgf::Player<char> &player) const override;

    bool is_draw(const bgf::Player<char> &player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class DiamondMinimaxPlayer : public bgf::Player<char>
{
private:
    static constexpr int maxDepth = 5;
    static constexpr int inf = 1000000;

    char opponent_symbol() const;

    // Longest unbroken run of `sym` along one direction.
    int longest_run(const DiamondBoard &b, char sym, int dx, int dy) const;

    // How good the position is for THIS player (positive = good).
    int evaluate(const DiamondBoard &b) const;

    int minimax(bgf::Board<char> &b, int depth, int alpha, int beta,bool maximizing,const bgf::Player<char> &me,const bgf::Player<char> &opp) const;

public:
    DiamondMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};
class DiamondConsoleUI : public bgf::ConsoleUI<char>
{
public:
    DiamondConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char> &player) override;
};
