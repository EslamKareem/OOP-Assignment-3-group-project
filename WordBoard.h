#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <set>
#include <vector>
using namespace std;

class WordBoard : public bgf::Board<char>{
private:
    static constexpr char blank = ' ';
    static constexpr int size = 3;

    set<string> dictionary;
    set<string> prefix2;
    set<string> suffix2;
    set<string> middle;

public:
    WordBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    vector<bgf::Move<char>> get_letter_moves() const;
    int count_threats() const;
};


class WordMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int maxDepth = 4;
    static constexpr int winScore = 10000;
   
    char opponent_symbol() const;
    int evaluate(bgf::Board<char>& b, char me, char opp) const;
    int minimax(bgf::Board<char>& b, int depth, int alpha , int beta , bool maximizing) const;

public:
    WordMinimaxPlayer(string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};


class WordConsoleUI : public bgf::ConsoleUI<char>{
public:
   WordConsoleUI();

   shared_ptr<bgf::Player<char>> create_player(const string& label, char symbol);
   array< shared_ptr<bgf::Player<char>>, 2> setup_players() override;
   optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};