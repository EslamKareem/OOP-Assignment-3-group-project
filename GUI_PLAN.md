# GUI_PLAN.md — FCAI Board Games (Win32 GUI)

Plan only. No code yet. This file is NOT part of the final zip.

Verified against: BoardGame_Framework.h, XO-Windows.cpp (GUI reference pattern), main.cpp (game list), and the .h/.cpp of all 11 games.

## 1. Ground rules carried from AGENTS.md

- Only add new files, flat in repo root: WinMain.cpp plus GUI_*.h / GUI_*.cpp. Never modify existing files.
- C++17, Windows system libs only (windows.h, windowsx.h, commctrl.h, gdi32, msimg32). No third-party libraries.
- Do NOT inherit GameEngine. Build it like XO-Windows.cpp with ui = nullptr. Human click -> submit_move(move). AI/Random -> step_ai() from a WM_TIMER, never blocking.
- Read the board only through get_board().get_display_matrix(). Read results via get_status() and get_status_message().
- Never call any _ConsoleUI method. Build players ourselves, mirroring each game setup_players().
- Never re-implement game rules. Ask the board: get_valid_moves(symbol) and submit_move().
- Compile after every phase; git status must show no existing file changed.

## 2. Per-game facts (verified from source)

All boards are bgf::Board<char> subclasses. All moves are
bgf::Move<char>(x, y, symbol) unless noted. All games use
bgf::GameEngine<char> with ui = nullptr.

| # | Game | Board class | Size (rows x cols) | Playable cells | Move encoding | Player symbols | Classes to construct |
|---|------|-------------|--------------------|----------------|---------------|----------------|----------------------|
| 1 | SUS | SUSBoard | 3 x 3 | all 9 | single click: Move(row, col, sym) | locked S / U | board SUSBoard; human bgf::Player<char>(name, sym, HUMAN); random bgf::RandomPlayer<char>(name, sym); AI SUSMinimaxPlayer(name, sym) |
| 2 | Four in a Row | FourInARowBoard | 6 x 7 | all 42 (click a column) | column click: Move(0, col, sym) — board drops to lowest empty row | X / O | board FourInARowBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI FourInARowMinimaxPlayer(name, sym) |
| 3 | 5x5 Tic-Tac-Toe | FiveBoard | 5 x 5 | all 25 | single click: Move(row, col, sym) | X / O | board FiveBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI FiveMinimaxPlayer(name, sym) |
| 4 | Word Tic-Tac-Toe | WordBoard | 3 x 3 | all 9 | click cell + pick letter A-Z: Move(row, col, UPPERCASE letter) | console uses A / B; moves carry any uppercase letter | board WordBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI WordMinimaxPlayer(name, sym) |
| 5 | Misere Tic-Tac-Toe | MisereBoard | 3 x 3 | all 9 | single click: Move(row, col, sym) | X / O | board MisereBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI: none exists — console falls back to RandomPlayer, do the same + TODO comment |
| 6 | Diamond Tic-Tac-Toe | DiamondBoard | 5 x 5 | 13 (diamond: row0 col2; rows1,3 cols1-3; row2 all; row4 col2) | single click: Move(row, col, sym) | X / O | board DiamondBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI: none exists — fall back to RandomPlayer + TODO comment |
| 7 | 4x4 Tic-Tac-Toe | FourBoard | 4 x 4 | all 16 (8 pre-placed: row0 O X O X, row3 X O X O) | two clicks (piece, then target): Move(to_row, to_col, sym, from_row, from_col) — slide to adjacent empty cell | X / O | board FourBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI FourBoardMinimaxPlayer(name, sym) |
| 8 | Pyramid Tic-Tac-Toe | game8::PyramidBoard | 3 x 5 | 9 (row0 col2; row1 cols1-3; row2 cols0-4; rest # invalid) | single click: Move(row, col, sym) | X / O | board game8::PyramidBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI game8::PyramidAIPlayer(name, sym) |
| 9 | Numerical Tic-Tac-Toe | NumBoard | 3 x 3 | all 9 | pick number chip, then cell: Move(row, col, 0 + number) | X (odd 1,3,5,7,9) / O (even 2,4,6,8); move symbol is the digit char | board NumBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI NumMinimaxPlayer(name, sym) |
| 10 | Obstacles Tic-Tac-Toe | ObsBoard | 6 x 6 | all 36 minus # obstacles (2 appear after every even move) | single click: Move(row, col, sym) | X / O | board ObsBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI ObsMinimaxPlayer(name, sym) |
| 11 | Infinity Tic-Tac-Toe | InfinityBoard | 3 x 3 | all 9 (max 6 active marks; oldest vanishes) | single click: Move(row, col, sym) | X / O | board InfinityBoard; human bgf::Player<char>; random bgf::RandomPlayer<char>; AI InfinityMinimaxPlayer(name, sym) |

### Per-game UI notes (verified)

- SUS: show both scores via SUSBoard::get_score(S) / get_score(U) on the player cards. Win = higher score after 9 moves.
- Four in a Row: click targets a whole column; the board finds the drop row itself (update_board ignores move.get_x()). Animate the drop.
- 5x5: win = more three-in-a-rows when n_moves >= 24 (engine quirk, leave as is). Show FiveBoard::count_sequences(X/O) as score chips.
- Word: needs dic.txt in the working folder (exists in repo). Player setup uses symbols A / B like the console UI; the human move carries any uppercase letter. Any completed 3-letter word wins for the mover — do not re-check words in the GUI.
- Misere: three in a row = LOSS (is_lose), so the engine reports GameStatus::LOSE with the opponent name in the status message. Show that honestly. No AI class exists yet; plug one in later behind a TODO.
- Diamond: only the 13 diamond-shaped cells accept clicks; the rest are drawn as inert. No AI class; fall back to Random + TODO.
- 4x4: two-click slide. Highlight legal targets from board.get_valid_moves(symbol) (they carry get_origin()). Draw the pre-placed opening layout from get_display_matrix().
- Pyramid: get_display_matrix() maps invalid # cells to a space and empty playable cells to -. Use the descriptor playable-cell list for shape; read marks from the display matrix.
- Numerical: chips come from NumBoard::get_available_numbers(symbol); click chip, then cell. Move symbol = 0 + number.
- Obstacles: obstacles appear inside update_board after each even move; repaint after every submit_move so new # cells show. Draw = board full.
- Infinity: oldest mark vanishes when a 7th is placed; never a draw (is_draw always false). Diff prev/current matrix to detect vanished marks for the pop-in animation.

## 3. Class design

One generic BoardView driven by small per-game descriptor classes. The view knows only geometry and input; the descriptors own the game facts.

### 3.1 GameDescriptor (abstract base, in GUI_GameDescriptor.h)

enum class MoveMode { SingleCell, ColumnClick, Slide, LetterPick, NumberPick };

class GameDescriptor {
public:
  virtual ~GameDescriptor() = default;

  // Identity (home card + game page)
  virtual std::string name() const = 0;
  virtual std::string tagline() const = 0;      // one line on the card
  virtual std::string category() const = 0;     // e.g. "2 players"
  virtual std::string rulesText() const = 0;    // shown on game page

  // Geometry
  virtual int rows() const = 0;
  virtual int columns() const = 0;
  // Cells that accept a move; default = all cells.
  virtual std::vector<std::pair<int, int>> playableCells() const;

  // Input
  virtual MoveMode moveMode() const = 0;

  // Facts the view needs to draw a mark
  virtual std::array<char, 2> symbols() const = 0;

  // Factories — the descriptor builds the game objects (rules stay in
  // the existing classes, never re-implemented here).
  virtual std::shared_ptr<bgf::Board<char>> makeBoard() const = 0;
  virtual std::shared_ptr<bgf::Player<char>> makePlayer(
      const std::string& name, char symbol,
      bgf::PlayerType type) const = 0;          // handles HUMAN/RANDOM/AI

  // Optional per-game side info for the player cards (scores, chips).
  // Empty string = nothing extra to show.
  virtual std::string sideInfo(const bgf::Board<char>& board) const {
    return {};
  }
};

### 3.2 Eleven concrete descriptors (in GUI_GameDescriptors.h/.cpp)

Small classes, one per game, each ~20 lines. Each implements makeBoard() / makePlayer() by constructing the exact classes from the table above (e.g. SusDescriptor::makePlayer returns SUSMinimaxPlayer for PlayerType::AI). playableCells() is overridden only for Diamond (13 cells) and Pyramid (9 cells); everyone else gets the full grid. moveMode() is ColumnClick for Four in a Row, Slide for 4x4, LetterPick for Word, NumberPick for Numerical, SingleCell for the rest. sideInfo() is overridden for SUS (scores via get_score), 5x5 (sequences via count_sequences), and Numerical (available numbers via get_available_numbers).

Misere and Diamond descriptors map PlayerType::AI to bgf::RandomPlayer<char> with a "// TODO: add a real AI" comment, exactly like their console UIs do.

### 3.3 BoardView (generic, in GUI_BoardView.h/.cpp)

An owner-drawn panel that renders any GameDescriptor + board matrix and reports user intent. It never touches game rules.

Responsibilities:
- Layout: cell rectangles from descriptor.rows()/columns() inside the panel rect; non-playable cells drawn inert (Diamond/Pyramid).
- Painting: premium dark style — panel GradientFill, rounded cells, 1px borders, soft shadow, Segoe UI bold marks, per-player colors (P1 green #3DDC97, P2 red #F0523D). Double-buffered (memory DC + BitBlt).
- Input per MoveMode:
  - SingleCell: click a playable cell -> onCellClick(row, col).
  - ColumnClick: click anywhere in a column -> onColumnClick(col).
  - Slide: first click selects one of your pieces, second click on a legal target -> onSlide(from, to); view asks the controller for legal targets via get_valid_moves.
  - LetterPick: click cell, then a letter from an on-view A-Z strip -> onLetterClick(row, col, letter).
  - NumberPick: click a number chip, then a cell -> onNumberClick(row, col, number).
- Animation state: hovered cell, selected piece/letter/number, pop-in scale (diff previous vs current display matrix), Four-in-a-Row drop animation, game-over border flash. All optional via a "reduce motion" flag; driven by a ~16 ms WM_TIMER.
- GDI cleanup: every brush/pen/font/bitmap freed in WM_DESTROY.

Interface (callbacks the controller subscribes to):

struct BoardViewCallbacks {
  std::function<void(int row, int col)> onCellClick;
  std::function<void(int col)> onColumnClick;
  std::function<void(int fromRow, int fromCol, int toRow, int toCol)> onSlide;
  std::function<void(int row, int col, char letter)> onLetterClick;
  std::function<void(int row, int col, int number)> onNumberClick;
};

Public API (sketch, names final at code time):
- void setDescriptor(const GameDescriptor& d)
- void setBoard(const std::vector<std::vector<char>>& matrix)
- void setSelectionState(...) / void highlightLegalTargets(...) for Slide mode.
- void setReduceMotion(bool)
- Callbacks set via setCallbacks(BoardViewCallbacks).

### 3.4 Screen wiring (in WinMain.cpp)

- WindowProc with a screen enum: Home, GameSetup, Gameplay, Settings.
- Home: title + tagline, grid of 11 cards built from the descriptor list (name, tagline, category, mini board glyph drawn with the same rounded-cell style, hover lift, Play button).
- GameSetup: two name edits, per-player type combo (Human / Random / Smart AI), Start button. Uses descriptor.makePlayer(name, symbol, type).
- Gameplay: BoardView centered in a framed panel; status bar ("Turn: <name> (<symbol>)" in the player color, gold underline); two player cards (name, symbol, type, sideInfo content); buttons Restart, Back to games, Rules. On human click: build the bgf::Move<char> per the game MoveMode, call engine.submit_move(move); if it returns false, shake the cell and show a short red status message. After a successful move, if the next player is not Human, call engine.step_ai() from the timer. Game over: banner with engine.get_status_message() + message box; board stays visible.
- Settings: only "Reduce motion" on/off. Nothing else.
- One std::unique_ptr<bgf::GameEngine<char>> g_game rebuilt on Start / Restart, exactly like XO-Windows.cpp.

### 3.5 New files (flat in repo root)

| File | Contents |
|------|----------|
| WinMain.cpp | WinMain, WindowProc, screen switching, Home/Game/Settings screens, engine wiring |
| GUI_Theme.h | palette, fonts, spacing constants (premium dark style) |
| GUI_GameDescriptor.h | MoveMode enum + GameDescriptor abstract base |
| GUI_GameDescriptors.h / .cpp | the 11 small descriptor classes |
| GUI_BoardView.h / .cpp | generic owner-drawn board view |
| GUI_PLAN.md | this plan (excluded from the final zip) |

Build command (unchanged from AGENTS.md):

g++ -std=c++17 -mwindows WinMain.cpp GUI_*.cpp NumBoard.cpp ObsBoard.cpp InfinityBoard.cpp FiveBoard.cpp WordBoard.cpp FourInARow_Game.cpp SUS_Game.cpp FourBoard.cpp game8.cpp Misere_Game.cpp Diamond_Game.cpp -o board_games_gui.exe -lgdi32 -lcomctl32 -lmsimg32

(main.cpp, XO-Windows.cpp, XO_Game.cpp excluded; dic.txt must sit in the working folder for the Word game.)

## 4. Phase order (each phase: compile, fix, git status, then next)

1. Phase 1: GUI_Theme.h + GUI_GameDescriptor.h + descriptors + GUI_BoardView rendering a static board (no engine yet).
2. Phase 2: engine wiring in WinMain.cpp — Home cards -> GameSetup -> Gameplay with submit_move / step_ai, status bar, player cards.
3. Phase 3: animations (hover, pop-in, drop, game-over flash), invalid move shake, Settings screen, GDI cleanup audit.
