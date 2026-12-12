#pragma once 
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <vector>
#include <optional>
#include <string>

class FourBoard : public bgf::Board<char>{
private:
    static constexpr char blank = ' ';
    static constexpr int size = 4;
    static constexpr int winLen = 3;
  
  
    public:
    FourBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool  is_win(const bgf::Player<char>& player) const override;
    bool  is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};  
    
class FourBoardMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int maxDepth = 4;
    static constexpr int winScore = 10000;

    char opponent_symbol() const;
    int score_lines(bgf::Board<char>& b, char who) const;
    int evaluate(bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& b, int depth, int alpha, int beta,
                bool maximizing) const;

public:
    FourBoardMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourBoardUI : public bgf::ConsoleUI<char> {
public:
    FourBoardUI();

    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};


