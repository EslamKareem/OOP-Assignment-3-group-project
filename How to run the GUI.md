# How to run the GUI

## Build (one time, both platforms)

From the repo root:

```bash
x86_64-w64-mingw32-g++ -std=c++17 -mwindows -static-libgcc -static-libstdc++ \
  -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic \
  WinMain.cpp GUI_*.cpp NumBoard.cpp ObsBoard.cpp InfinityBoard.cpp FiveBoard.cpp \
  WordBoard.cpp FourInARow_Game.cpp SUS_Game.cpp FourBoard.cpp game8.cpp \
  Misere_Game.cpp Diamond_Game.cpp -o board_games_gui.exe -lgdi32 -lcomctl32 -lmsimg32
```

The `.exe` is already built at `board_games_gui.exe`.

---

## Linux (run under Wine)

```bash
cd "/home/eslam/Documents/Work space/for A3/OOP-Assignment-3-group-project"
cp /usr/x86_64-w64-mingw32/bin/libwinpthread-1.dll .
wine board_games_gui.exe
```

Requires `wine` and `x86_64-w64-mingw32-g++` installed.

---

## Windows

```cmd
board_games_gui.exe
```

Just double-click `board_games_gui.exe` or run from cmd/PowerShell. No extra DLLs needed on Windows.

---

## Notes

- `dic.txt` must be in the working folder for the **Word Tic-Tac-Toe** game (it's already in the repo).
- **Smart AI** now works for all games (Misere/Diamond fall back to Random like the console UI).
- **Scores** track wins/losses per player; shown in the header.
- **Continue** keeps scores; **New Game / Reset** resets them to 0.
- No Undo button (rule: no fake features).
