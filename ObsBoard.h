#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>
using namespace std;

class ObsBoard : public bgf::Board<char> {
private:
    static constexpr char blank = ' ';
    static constexpr char obstacle = '#';
    static constexpr int size = 6;
    static constexpr int winLen = 4;

    vector<vector<pair<int, int>>> round_obstacles;
public:
    bool random_obstacles = true;

    ObsBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class ObsMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int maxDepth = 3;
    static constexpr int winScore = 10000;

    char opponent_symbol() const;
    int evaluate(bgf::Board<char>& b, char me, char opp) const;
    int minimax(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing) const;

public:
    ObsMinimaxPlayer(string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};

class ObsConsoleUI : public bgf::ConsoleUI<char> {
private:
    shared_ptr<bgf::Player<char>> create_player(const string& label, char symbol);
public:
    ObsConsoleUI();

    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};