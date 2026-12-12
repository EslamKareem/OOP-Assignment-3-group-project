#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <limits>
#include <memory>
#include <vector>
using namespace std;

class InfinityBoard : public bgf::Board<char>{
private:
    static constexpr char blank = ' ';
    static constexpr int size = 3;
    static constexpr int maxActiveMarks = 6;

    deque<bgf::Move<char>> active_moves;
    vector<bgf::Move<char>> removed_moves;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class InfinityMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int maxDepth = 4;
    static constexpr int winScore = 10000;
   
    char opponent_symbol() const;
    int evaluate(bgf::Board<char>& b, char me, char opp) const;
    int minimax(bgf::Board<char>& b, int depth, int alpha , int beta , bool maximizing) const;
public:
    InfinityMinimaxPlayer(string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};


class InfinityConsoleUI : public bgf::ConsoleUI<char>{
public:
   InfinityConsoleUI();

   shared_ptr<bgf::Player<char>> create_player(const string& label, char symbol);
   array< shared_ptr<bgf::Player<char>>, 2> setup_players() override;
   optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};