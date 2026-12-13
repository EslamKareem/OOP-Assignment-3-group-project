#include "BoardGame_Framework.h"
#include "NumBoard.h"
#include "ObsBoard.h"
#include "InfinityBoard.h"
#include "FiveBoard.h"
#include "WordBoard.h"
#include "FourInARow_Game.h"
#include "SUS_Game.h"
#include "FourBoard.h"
#include "game8.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include <array>
#include <iostream>
#include <memory>
#include <limits>
using namespace std;

void play_num()
{
  shared_ptr<NumBoard> board = make_shared<NumBoard>();
  shared_ptr<NumConsoleUI> ui = make_shared<NumConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_obs()
{
  shared_ptr<ObsBoard> board = make_shared<ObsBoard>();
  shared_ptr<ObsConsoleUI> ui = make_shared<ObsConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_inf()
{
  shared_ptr<InfinityBoard> board = make_shared<InfinityBoard>();
  shared_ptr<InfinityConsoleUI> ui = make_shared<InfinityConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_five()
{
  shared_ptr<FiveBoard> board = make_shared<FiveBoard>();
  shared_ptr<FiveConsoleUI> ui = make_shared<FiveConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_word()
{
  shared_ptr<WordBoard> board = make_shared<WordBoard>();
  shared_ptr<WordConsoleUI> ui = make_shared<WordConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_four()
{
  shared_ptr<FourInARowBoard> board = make_shared<FourInARowBoard>();
  shared_ptr<FourInARowConsoleUI> ui = make_shared<FourInARowConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_sus()
{
  shared_ptr<SUSBoard> board = make_shared<SUSBoard>();
  shared_ptr<SUSConsoleUI> ui = make_shared<SUSConsoleUI>();
  ui->set_board(board.get());
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
  ui->display_final_scores(*board);
}

void play_seven()
{
  shared_ptr<FourBoard> board = make_shared<FourBoard>();
  shared_ptr<FourBoardUI> ui = make_shared<FourBoardUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_misere()
{
  auto board = make_shared<MisereBoard>();
  auto ui = make_shared<MisereConsoleUI>();
  auto players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_diamond()
{
  auto board = make_shared<DiamondBoard>();
  auto ui = make_shared<DiamondConsoleUI>();
  auto players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

int main()
{
  while (true)
  {
    std::cout << "\n==============================\n"
              << "   FCAI Board Games Menu\n"
              << "==============================\n"
              << "1. SUS\n"
              << "2. Four in a Row\n"
              << "3. 5 x 5 Tic-Tac-Toe\n"
              << "4. Word Tic-Tac-Toe\n"
              << "5. Misere Tic-Tac-Toe\n"
              << "6. Diamond Tic-Tac-Toe\n"
              << "7. 4 x 4 Tic-Tac-Toe\n"
              << "8. Pyramid Tic-Tac-Toe\n"
              << "9. Numerical Tic-Tac-Toe\n"
              << "10. Obstacles Tic-Tac-Toe\n"
              << "11. Infinity Tic-Tac-Toe\n"
              << "0. Exit\n"
              << "Choose a game: ";

    int choice;
    if (!(std::cin >> choice))
    {
      if (std::cin.eof())
        break;
      std::cin.clear();
      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      continue;
    }

    if (choice == 0)
      break;

    switch (choice)
    {
    case 1:
      play_sus();
      break;
    case 2:
      play_four();
      break;
    case 3:
      play_five();
      break;
    case 4:
      play_word();
      break;
    case 5:
      play_misere();
      break;

    case 6:
      play_diamond();
      break;
    case 7:
      play_seven();
      break;
    case 8:
      game8::run_game8();
      break;
    case 9:
      play_num();
      break;
    case 10:
      play_obs();
      break;
    case 11:
      play_inf();
      break;
    default:
      std::cout << "Invalid choice. Try again.\n";
      break;
    }
  }
  return 0;
}
