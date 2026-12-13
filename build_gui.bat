@echo off
g++ -std=c++17 -mwindows WinMain.cpp GUI_*.cpp NumBoard.cpp ObsBoard.cpp InfinityBoard.cpp FiveBoard.cpp WordBoard.cpp FourInARow_Game.cpp SUS_Game.cpp FourBoard.cpp game8.cpp Misere_Game.cpp Diamond_Game.cpp -o board_games_gui.exe -lgdi32 -lcomctl32 -lmsimg32
