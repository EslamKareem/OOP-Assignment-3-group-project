#include <iostream>
#include <limits>
#include <cstdlib>
#include <algorithm>
#include <utility>
#include <random>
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

bool MisereBoard::undo_move(const bgf::Move<char> &move)
{

    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] == BLANK)
        return false;

    board[x][y] = BLANK;
    n_moves--;

    return true;
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const
{
    return std::make_unique<MisereBoard>(*this);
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

MisereMinimaxPlayer::MisereMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char MisereMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int MisereMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha,
                                 int beta, bool maximizing,
                                 const bgf::Player<char> &me,
                                 const bgf::Player<char> &opp) const
{
    const MisereBoard *mb = dynamic_cast<const MisereBoard *>(&b);
    if (!mb)
        return 0;

    // Whoever moved last is the player who is NOT to move now.
    // If that player lined up three marks, they lost the game.
    if (maximizing)
    {
        if (mb->is_lose(opp))
            return inf - depth; // opponent lined up -> this player wins
        if (mb->is_draw(me))
            return 0;
    }
    else
    {
        if (mb->is_lose(me))
            return -(inf - depth); // this player lined up -> this player lost
        if (mb->is_draw(me))
            return 0;
    }

    if (maximizing)
    {
        int best = -inf;
        std::vector<bgf::Move<char>> moves = mb->get_valid_moves(this->symbol);
        for (const bgf::Move<char> &m : moves)
        {
            b.update_board(m);
            best = std::max(best, minimax(b, depth + 1, alpha, beta, false, me, opp));
            b.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha)
                break; // the opponent already has a better answer
        }
        return best;
    }

    int best = inf;
    std::vector<bgf::Move<char>> moves = mb->get_valid_moves(opponent_symbol());
    for (const bgf::Move<char> &m : moves)
    {
        b.update_board(m);
        best = std::min(best, minimax(b, depth + 1, alpha, beta, true, me, opp));
        b.undo_move(m);
        beta = std::min(beta, best);
        if (beta <= alpha)
            break;
    }
    return best;
}

std::optional<bgf::Move<char>> MisereMinimaxPlayer::choose_move()
{
    const bgf::Board<char> *board = this->get_board_ptr();
    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim)
        return std::nullopt;

    MisereBoard *mb = dynamic_cast<MisereBoard *>(sim.get());
    if (!mb)
        return std::nullopt;

    bgf::Player<char> me(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp(this->name, opponent_symbol(), bgf::PlayerType::AI);

    std::vector<bgf::Move<char>> moves = mb->get_valid_moves(this->symbol);
    if (moves.empty())
        return std::nullopt;
    
    // Every move that scores the same is equally good, so keep them all and
    // pick one at random instead of always taking the first one.
    static std::mt19937 rng{std::random_device{}()};

    int bestScore = -inf;
    std::vector<bgf::Move<char>> best;

    for (const bgf::Move<char> &m : moves)
    {
        mb->update_board(m);
        int score = minimax(*sim, 1, -inf, inf, false, me, opp);
        mb->undo_move(m);

        if (score > bestScore)
        {
            bestScore = score;
            best.clear();
            best.push_back(m);
        }
        else if (score == bestScore)
        {
            best.push_back(m);
        }
    }
    std::uniform_int_distribution<int> dist(0, static_cast<int>(best.size()) - 1);
    return best[dist(rng)];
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
            return std::make_shared<MisereMinimaxPlayer>(name, symbol);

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
