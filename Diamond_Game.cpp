#include <iostream>
#include <limits>
#include <cstdlib>
#include <algorithm>
#include <utility>
#include <random>
#include "Diamond_Game.h"

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, BLANK)
{
}

bool DiamondBoard::is_valid_cell(int x, int y) const
{

    if (!in_bounds(x, y))
        return false;

    if (x == 0 || x == 4)
        return y == 2;

    if (x == 1 || x == 3)
        return y >= 1 && y <= 3;

    return true;
}

bool DiamondBoard::update_board(const bgf::Move<char> &move)
{

    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (move.has_origin())
        return false;

    if (!is_valid_cell(x, y))
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    if (board[x][y] != BLANK)
        return false;

    board[x][y] = symbol;
    n_moves++;

    return true;
}

std::vector<std::vector<std::pair<int, int>>>
DiamondBoard::get_lines(char symbol, int length, int dx, int dy) const
{

    std::vector<std::vector<std::pair<int, int>>> lines;

    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {

            std::vector<std::pair<int, int>> current_line;

            for (int k = 0; k < length; k++)
            {

                int x = i + k * dx;
                int y = j + k * dy;

                if (!is_valid_cell(x, y))
                    break;

                if (board[x][y] != symbol)
                    break;

                current_line.push_back({x, y});
            }

            if (current_line.size() == length)
            {
                lines.push_back(current_line);
            }
        }
    }

    return lines;
}

bool DiamondBoard::has_winning_pattern(char symbol) const
{

    int dx[4] = {0, 1, 1, 1};
    int dy[4] = {1, 0, 1, -1};

    // Try every pair of different directions
    for (int d1 = 0; d1 < 4; d1++)
    {

        for (int d2 = 0; d2 < 4; d2++)
        {

            if (d1 == d2)
                continue;

            std::vector<std::vector<std::pair<int, int>>> lines3 =
                get_lines(symbol, 3, dx[d1], dy[d1]);

            std::vector<std::vector<std::pair<int, int>>> lines4 =
                get_lines(symbol, 4, dx[d2], dy[d2]);

            // Compare every line of 3 with every line of 4
            for (int i = 0; i < lines3.size(); i++)
            {
                for (int j = 0; j < lines4.size(); j++)
                {

                    int common_cells = 0;

                    for (int a = 0; a < 3; a++)
                    {
                        for (int b = 0; b < 4; b++)
                        {

                            if (lines3[i][a] == lines4[j][b])
                            {
                                common_cells++;
                            }
                        }
                    }

                    if (common_cells == 1)
                        return true;
                }
            }
        }
    }

    return false;
}

bool DiamondBoard::undo_move(const bgf::Move<char> &move)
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

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const
{
    return std::make_unique<DiamondBoard>(*this);
}

bool DiamondBoard::is_win(const bgf::Player<char> &player) const
{

    return has_winning_pattern(player.get_symbol());
}

bool DiamondBoard::is_draw(const bgf::Player<char> &player) const
{

    if (n_moves < 13)
        return false;

    if (has_winning_pattern('X') || has_winning_pattern('O'))
        return false;

    return true;
}

std::vector<bgf::Move<char>>
DiamondBoard::get_valid_moves(char symbol) const
{

    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {

            if (is_valid_cell(i, j) && board[i][j] == BLANK)
            {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }

    return moves;
}
DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(5)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
DiamondConsoleUI::setup_players()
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
            return std::make_shared<DiamondMinimaxPlayer>(name, symbol);

        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char DiamondMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::longest_run(const DiamondBoard &b, char sym,
                                      int dx, int dy) const
{
    int best = 0;

    for (int i = 0; i < b.get_rows(); i++)
    {
        for (int j = 0; j < b.get_columns(); j++)
        {
            int length = 0;
            int x = i;
            int y = j;

            while (b.in_bounds(x, y) && b.get_cell(x, y) == sym)
            {
                length++;
                x += dx;
                y += dy;
            }

            if (length > best)
                best = length;
        }
    }

    return best;
}

int DiamondMinimaxPlayer::evaluate(const DiamondBoard &b) const
{
    static const int dx[4] = {0, 1, 1, 1};
    static const int dy[4] = {1, 0, 1, -1};

    char opp = opponent_symbol();
    int score = 0;
    int myThrees = 0;
    int myFours = 0;
    int oppThrees = 0;
    int oppFours = 0;

    for (int d = 0; d < 4; d++)
    {
        int mine = longest_run(b, this->symbol, dx[d], dy[d]);
        int theirs = longest_run(b, opp, dx[d], dy[d]);

        score += mine * mine - theirs * theirs;

        if (mine >= 3)
            myThrees++;
        if (mine >= 4)
            myFours++;
        if (theirs >= 3)
            oppThrees++;
        if (theirs >= 4)
            oppFours++;
    }

    if (myThrees >= 2 && myFours >= 1)
        score += 200;
    if (oppThrees >= 2 && oppFours >= 1)
        score -= 200;

    return score;
}

int DiamondMinimaxPlayer::minimax(bgf::Board<char> &b, int depth, int alpha,
                                  int beta, bool maximizing,
                                  const bgf::Player<char> &me,
                                  const bgf::Player<char> &opp) const
{
    const DiamondBoard *db = dynamic_cast<const DiamondBoard *>(&b);
    if (!db)
        return 0;

    // Whoever moved last is the player who is NOT to move now.
    if (maximizing)
    {
        if (db->is_win(opp))
            return -(inf - depth); // the opponent just completed the pattern
        if (db->is_draw(me))
            return 0;
    }
    else
    {
        if (db->is_win(me))
            return inf - depth; // this player just completed the pattern
        if (db->is_draw(me))
            return 0;
    }

    if (depth >= maxDepth)
        return evaluate(*db);

    if (maximizing)
    {
        int best = -inf;
        std::vector<bgf::Move<char>> moves = db->get_valid_moves(this->symbol);
        for (const bgf::Move<char> &m : moves)
        {
            b.update_board(m);
            best = std::max(best, minimax(b, depth + 1, alpha, beta, false, me, opp));
            b.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha)
                break;
        }
        return best;
    }

    int best = inf;
    std::vector<bgf::Move<char>> moves = db->get_valid_moves(opponent_symbol());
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

std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move()
{
    const bgf::Board<char> *board = this->get_board_ptr();
    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim)
        return std::nullopt;

    DiamondBoard *db = dynamic_cast<DiamondBoard *>(sim.get());
    if (!db)
        return std::nullopt;

    bgf::Player<char> me(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp(this->name, opponent_symbol(), bgf::PlayerType::AI);

    std::vector<bgf::Move<char>> moves = db->get_valid_moves(this->symbol);
    if (moves.empty())
        return std::nullopt;

    // Every move that scores the same is equally good, so keep them all and
    // pick one at random instead of always taking the first one.
    static std::mt19937 rng{std::random_device{}()};

    int bestScore = -inf;
    std::vector<bgf::Move<char>> best;

    for (const bgf::Move<char> &m : moves)
    {
        db->update_board(m);

        int score;
        if (db->is_win(me))
            score = inf; // winning right now beats any search result
        else
            score = minimax(*sim, 1, -inf, inf, false, me, opp);

        db->undo_move(m);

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

std::optional<bgf::Move<char>>
DiamondConsoleUI::get_human_move(const bgf::Player<char> &player)
{

    int x, y;

    std::cout << "\n"
              << player.get_name()
              << " (" << player.get_symbol()
              << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) ||
           x < 0 || x > 4 || y < 0 || y > 4)
    {
        if (std::cin.eof()) exit(0);

        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
