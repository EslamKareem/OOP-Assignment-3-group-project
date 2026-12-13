
#pragma once
#include <array>
#include <memory>
#include <optional>
#include <string>
#include "BoardGame_Framework.h"
#include <vector>

class MisereBoard : public bgf::Board<char>
{

private:
    static constexpr char BLANK = ' ';

    // Checks if a player has three marks in a row
    bool has_three_in_row(char symbol) const;

public:
    MisereBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;

    bool is_win(const bgf::Player<char> &player) const override;

    bool is_lose(const bgf::Player<char> &player) const override;

    bool is_draw(const bgf::Player<char> &player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class MisereMinimaxPlayer : public bgf::Player<char>
{
private:
    static constexpr int inf = 1000000;
    char opponent_symbol() const;
    int minimax(bgf::Board<char> &b, int depth, int alpha, int beta, bool maximizing,const bgf::Player<char> &me,const bgf::Player<char> &opp) const;

public:
    MisereMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class MisereConsoleUI : public bgf::ConsoleUI<char>
{
public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char> &player) override;
};
