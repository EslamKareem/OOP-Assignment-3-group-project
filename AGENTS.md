# CS213 Assignment 3 – Win32 GUI "FCAI Board Games" (premium dark style)

Read first: BoardGame_Framework.h, XO-Windows.cpp, main.cpp, and the .h/.cpp
of ALL 11 games. Never guess a class name, symbol or Move encoding.

## HARD RULES

1. Do NOT modify BoardGame*Framework.h or ANY existing file. Only add new
   files. Put them FLAT in the repo root (the assignment requires one
   directory): WinMain.cpp plus GUI*\_.h / GUI\_\_.cpp.
2. C++17 + Windows system libs only: windows.h, windowsx.h, commctrl.h,
   gdi32, msimg32 (GradientFill/AlphaBlend). NO third-party libraries, no
   web view, no Electron/Qt/SDL/ImGui/GDI+ add-ons, no external images.
3. Do not inherit GameEngine. Build it like XO-Windows.cpp with ui = nullptr.
   Human click -> submit_move(move). AI/Random -> step_ai() from a WM_TIMER
   (never in a loop, never blocking). Read the board ONLY through
   get_board().get_display_matrix(); read results via get_status() and
   get_status_message().
4. NEVER call any _ConsoleUI method (setup*players, get_human_move,
   display*_): they use cin/cout. Build players yourself like each game's
   setup_players() does.
5. Do NOT re-implement game rules (no win-line detection, no move validity
   logic). Ask the board: get_valid_moves(symbol) and submit_move().
6. No fake features: no Undo, no sound, no "popular/recent" lists, no online
   anything. Only show settings that really work.
7. The students must understand every line: small functions, descriptive
   names, a comment on every non-obvious line, no macros/tricks beyond Win32.
8. After EVERY phase: compile, fix all errors, report the exact command and
   result, and run `git status` to prove no existing file changed. Do not
   start the next phase until the build passes. If a phase is too big, split
   it and ask.
9. Priority: all 11 games fully playable > polish. Cut polish before
   cutting a game.

## Build command (MSYS2/MinGW, run from the repo root)

g++ -std=c++17 -mwindows WinMain.cpp GUI\_\*.cpp NumBoard.cpp ObsBoard.cpp
InfinityBoard.cpp FiveBoard.cpp WordBoard.cpp FourInARow_Game.cpp
SUS_Game.cpp FourBoard.cpp game8.cpp Misere_Game.cpp Diamond_Game.cpp
-o board_games_gui.exe -lgdi32 -lcomctl32 -lmsimg32
(Exclude main.cpp, XO-Windows.cpp and XO_Game.cpp. dic.txt must be in the
working folder for the Word game.)

## Facts verified from the repo code

Moves are bgf::Move<char>(x, y, symbol) passed to submit_move():

- Single click on a cell -> Move(row, col, player.get_symbol()): SUS(3x3),
  Misere(3x3), Diamond(5x5, only part is playable), 5x5, Obstacles(6x6,
  '#' = obstacle), Infinity(3x3), Pyramid(3x5, '#' = INVALID cell).
- Four-in-a-row (6x7): click a COLUMN -> Move(0, col, symbol).
- Word: click cell + pick letter A-Z -> Move(row, col, UPPERCASE letter).
- Numerical: player 'X' uses odd numbers 1,3,5,7,9; 'O' uses even 2,4,6,8.
  Show clickable number chips from NumBoard::get_available_numbers(symbol);
  click chip, then cell -> Move(row, col, '0' + number).
- 4x4: two clicks. Click own piece, then target ->
  Move(to_row, to_col, symbol, from_row, from_col). Highlight legal
  targets from board.get_valid_moves(symbol) (use get_origin()).
- SUS: players are locked to 'S' ("Player S") and 'U' ("Player U"); show
  both scores via SUSBoard::get_score('S' / 'U').
- Player types: Human = bgf::Player<char>(name, symbol, PlayerType::HUMAN);
  Random = bgf::RandomPlayer<char>(name, symbol); Smart AI = that game's own
  Minimax/AI class. Misere and Diamond have NO Smart AI yet (console falls
  back to Random): do the same and leave a TODO comment so it is trivial to
  plug in later. Copy exact symbols/class names from each setup_players().

## Visual identity (premium dark tabletop; consistent in every screen)

Palette (adjust freely): background #0B1020 with a soft darker vignette,
panels #151B2E, cells #1A2236 with a 1px #2B3550 border, hover border
violet #7C5CFF, active-turn/score highlight gold #F5C451, text #EAEAEA /
muted #8B93A7. Player colors are per PLAYER (not per symbol): Player 1 green
#3DDC97, Player 2 red #F0523D. Font: Segoe UI (bold for marks).
Style: owner-drawn rounded cells, thin borders, soft shadow via a darker
offset rounded rect, subtle top-to-bottom GradientFill on panels, no neon
overload. Double-buffer every paint (memory DC + BitBlt). Free every GDI
object (brush/pen/font/bitmap) in WM_DESTROY.
Motion (WM_TIMER ~16 ms, all optional via a "Reduce motion" toggle):
hover fade on cards/cells; a short pop-in scale when a new mark appears
(detected by diffing the previous and current display matrix); a drop
animation for Four-in-a-row; a flash of the board border on game over.
There is NO winning-line highlight (the engine does not expose it and rules
must not be duplicated).

## Screens

1. Home: title + tagline, a big "Play" area and a grid of 11 game cards.
   Each card = a mini GDI-drawn board glyph, name, one-line description,
   "2 players", category, Play button, hover lift.
2. Game page (after clicking a card): large title, rules text, player setup
   (two name boxes; per player Human / Random / Smart AI), Start button.
3. Gameplay: framed centered board panel (rounded, gradient), top status
   bar ("Turn: <name> (<symbol>)" in the player's color, gold underline),
   two player cards (name, symbol, type, SUS score / Numerical remaining
   chips), buttons Restart, Back to games, Rules. Game over: banner with
   get_status_message() plus a message box; board stays visible.
4. Settings (small): Reduce motion on/off. Nothing else.
   Invalid moves (submit_move returns false): shake the clicked cell briefly
   and show a short red message in the status bar.

## The 11 games (name - rule summary for the cards)

SUS - place S or U, score each S-U-S line. Four in a Row - drop marks in
columns, connect 4. 5x5 Tic-Tac-Toe - most three-in-a-rows wins. Word
Tic-Tac-Toe - build a valid 3-letter word. Misere - avoid making three.
Diamond - complete a 3-line and a 4-line at once. 4x4 - slide tokens to
align three. Pyramid - three-in-a-row on a pyramid board. Numerical - make a
line sum to 15. Obstacles - 6x6, obstacles appear each round, align four.
Infinity - oldest marks vanish, align three.
(Check each game's code for the true rule details before writing text.)
