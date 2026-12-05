#include "BoardGame_Framework.h"
#include "NumBoard.h"
#include "ObsBoard.h"
#include <array>
#include <iostream>
#include <memory>
#include <limits>

void play_num() {
  shared_ptr<NumBoard> board = make_shared<NumBoard>();
  shared_ptr<NumConsoleUI> ui = make_shared<NumConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_obs(){
  shared_ptr<ObsBoard> board = make_shared<ObsBoard>();
  shared_ptr<ObsConsoleUI> ui = make_shared<ObsConsoleUI>();
  array<shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

int main() {
  while (true) {
    std::cout << "\n==============================\n"
              << "   FCAI Board Games Menu\n"
              << "==============================\n"
              << "1. Numerical Tic-Tac-Toe\n"
              << "2. Obstacles Tic-Tac-Toe\n"
              << "0. Exit\n"
              << "Choose a game: ";

    int choice;
    if (!(std::cin >> choice)) {
      if(std::cin.eof()) break;
      std::cin.clear();
      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      continue;
    }

    if (choice == 0)
      break;

    switch (choice) {
    case 1:
      play_num();
      break;
    case 2:
      play_obs();
      break;
    default:
      std::cout << "Invalid choice. Try again.\n";
      break;
    }
  }
  return 0;
}
