#include <iostream>
#include <limits>
#include <cstdlib>
#include "Misere_Game.h"

MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, BLANK)
{
}

bool MisereBoard::has_three_in_row(char symbol) const
{

    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol)
        {
            return true;
        }
    }

    for (int j = 0; j < 3; j++)
    {
        if (board[0][j] == symbol &&
            board[1][j] == symbol &&
            board[2][j] == symbol)
        {
            return true;
        }
    }

    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol)
    {
        return true;
    }

    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol)
    {
        return true;
    }

    return false;
}

bool MisereBoard::update_board(const bgf::Move<char> &move)
{

    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;

    if (move.has_origin())
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    if (board[x][y] != BLANK)
        return false;

    board[x][y] = symbol;
    n_moves++;

    return true;
}

bool MisereBoard::is_win(const bgf::Player<char> &player) const
{
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char> &player) const
{

    return has_three_in_row(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char> &player) const
{

    if (n_moves < 9)
        return false;

    if (has_three_in_row('X') || has_three_in_row('O'))
        return false;

    return true;
}

std::vector<bgf::Move<char>>
MisereBoard::get_valid_moves(char symbol) const
{

    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {

            if (board[i][j] == BLANK)
            {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }

    return moves;
}
MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MisereConsoleUI::setup_players()
{

    auto create_player = [this](const std::string &label, char symbol)
        -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:
            display_message("Smart AI is not implemented yet. Using Random Player.");
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>>
MisereConsoleUI::get_human_move(const bgf::Player<char> &player)
{

    int x, y;

    std::cout << "\n"
              << player.get_name()
              << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) ||
           x < 0 || x > 2 || y < 0 || y > 2)
    {
        if (std::cin.eof()) exit(0);

        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
