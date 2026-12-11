#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
using namespace std;

class FiveBoard : public bgf::Board<char>{
private:
    static constexpr char blank = ' ';
    static constexpr int size = 5;
    static constexpr int maxMoves = 24;

    char get_opponent_symbol(char sym) const;

public:
    FiveBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    int count_sequences(char symbol) const;
};


class FiveMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int maxDepth = 4;
    static constexpr int winScore = 10000;

    char opponent_symbol() const;
    int evaluate(bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& b, int depth, int alpha , int beta , bool maximizing) const;

public:
    FiveMinimaxPlayer(string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};


class FiveConsoleUI : public bgf::ConsoleUI<char>{
public:
   FiveConsoleUI();

   array< shared_ptr<bgf::Player<char>>, 2> setup_players() override;
   optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};