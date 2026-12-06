# Task 1 — Game Framework Design

## UML Class Diagram (PlantUML)

@startuml
!theme vibrant
skinparam classAttributeIconSize 0
skinparam packageStyle rectangle

title Board Game Framework (bgf) + XO Example (Console & GUI)

legend right
  <b>How to read this diagram</b>
  ----
  <i>Italic + {abstract}</i> = pure virtual (= 0): MUST be overridden
  <<virtual>> = has a default body: override ONLY if the game needs it
  <<override>> = overrides a base-class method
  ----
  Solid line + hollow triangle = inheritance
  Hollow diamond (o--) = holds a shared_ptr (aggregation)
  Plain arrow (-->) = non-owning pointer (association)
  Dashed arrow (..>) = uses / depends on
end legend

' =====================================================================
'  ENUMS
' =====================================================================
package "Framework (namespace bgf) - NEVER modified" {

enum PlayerType <<enumeration>> {
  HUMAN
  RANDOM
  AI
}

enum GameStatus <<enumeration>> {
  IN_PROGRESS
  WIN
  LOSE
  DRAW
}

' =====================================================================
'  CORE CLASSES
' =====================================================================
class "Move<T>" as Move <<template>> {
  # x : int
  # y : int
  # symbol : T
  # origin : std::optional<std::pair<int,int>>
  --
  + Move(x : int, y : int, symbol : T)
  + Move(x : int, y : int, symbol : T, from_x : int, from_y : int)
  + Move(x : int, y : int, symbol : T, origin : std::optional<std::pair<int,int>>)
  + ~Move() <<virtual>>
  --
  + get_x() : int
  + get_y() : int
  + get_symbol() : T
  + get_origin() : std::optional<std::pair<int,int>>
  + get_from_x() : std::optional<int>
  + get_from_y() : std::optional<int>
  + has_origin() : bool
}

abstract class "Board<T>" as Board <<template>> {
  # rows : int
  # columns : int
  # board : std::vector<std::vector<T>>
  # n_moves : int
  --
  + Board(rows : int, columns : int, blank : T = T{})
  + ~Board() <<virtual>>
  .. MUST override (pure virtual) ..
  + {abstract} update_board(move : const Move<T>&) : bool
  + {abstract} is_win(player : const Player<T>&) const : bool
  + {abstract} is_draw(player : const Player<T>&) const : bool
  .. Optional hooks (default body) ..
  + is_lose(player : const Player<T>&) const : bool <<virtual, default false>>
  + undo_move(move : const Move<T>&) : bool <<virtual, default false>>
  + clone() const : std::unique_ptr<Board<T>> <<virtual, default nullptr>>
  + get_valid_moves(symbol : T) const : std::vector<Move<T>> <<virtual, default empty>>
  + get_display_matrix() const : std::vector<std::vector<T>> <<virtual, default = board>>
  .. Ready-made helpers ..
  + game_is_over(player : const Player<T>&) const : bool <<virtual>>
  + get_board_matrix() const : const std::vector<std::vector<T>>&
  + get_rows() const : int
  + get_columns() const : int
  + get_n_moves() const : int
  + get_cell(x : int, y : int) const : T
  + in_bounds(x : int, y : int) const : bool
}

class "Player<T>" as Player <<template>> {
  # name : std::string
  # symbol : T
  # type : PlayerType
  # boardPtr : const Board<T>*
  --
  + Player(name : std::string, symbol : T, type : PlayerType)
  + ~Player() <<virtual>>
  + get_name() const : std::string
  + get_symbol() const : T
  + get_type() const : PlayerType
  + set_board_ptr(b : const Board<T>*) : void
  + get_board_ptr() const : const Board<T>*
  + choose_move() : std::optional<Move<T>> <<virtual, default nullopt>>
}

class "RandomPlayer<T>" as RandomPlayer <<template>> {
  - rng : std::mt19937
  --
  + RandomPlayer(name : std::string, symbol : T)
  + choose_move() : std::optional<Move<T>> <<override>>
}

abstract class "UI<T>" as UI <<template>> {
  --
  + ~UI() <<virtual>>
  + {abstract} display_message(message : const std::string&) : void
  + {abstract} display_board_matrix(matrix : const std::vector<std::vector<T>>&) const : void
  + {abstract} setup_players() : std::array<std::shared_ptr<Player<T>>, 2>
  + {abstract} get_human_move(player : const Player<T>&) : std::optional<Move<T>>
}

abstract class "ConsoleUI<T>" as ConsoleUI <<template>> {
  # cell_width : int
  --
  + ConsoleUI(width : int = 3)
  + display_message(message : const std::string&) : void <<override>>
  + display_board_matrix(matrix : const std::vector<std::vector<T>>&) const : void <<override>>
  # prompt_player_name(label : const std::string&) : std::string
  # prompt_player_type(label : const std::string&) : PlayerType
}

class "GameEngine<T>" as GameEngine <<final>> <<template>> {
  - boardPtr : std::shared_ptr<Board<T>>
  - players : std::array<std::shared_ptr<Player<T>>, 2>
  - ui : std::shared_ptr<UI<T>>
  - current_turn : int
  - status : GameStatus
  - status_message : std::string
  --
  + GameEngine(board : std::shared_ptr<Board<T>>,
               players : std::array<std::shared_ptr<Player<T>>, 2>,
               ui : std::shared_ptr<UI<T>> = nullptr)
  + get_board() const : const Board<T>&
  + get_current_player() const : const Player<T>&
  + get_status() const : GameStatus
  + get_status_message() const : std::string
  .. used by BOTH console and GUI ..
  + submit_move(move : const Move<T>&) : bool
  .. GUI mode ..
  + step_ai() : bool
  .. Console mode (blocking loop) ..
  + run() : void
}

}

' =====================================================================
'  XO EXAMPLE (given with the assignment)
' =====================================================================
package "XO Example (extends the framework, T = char)" {

  class XOBoard {
    - {static} BLANK : char
    --
    + XOBoard()
    + update_board(move : const Move<char>&) : bool <<override>>
    + undo_move(move : const Move<char>&) : bool <<override>>
    + is_win(player : const Player<char>&) const : bool <<override>>
    + is_draw(player : const Player<char>&) const : bool <<override>>
    + clone() const : std::unique_ptr<Board<char>> <<override>>
    + get_valid_moves(symbol : char) const : std::vector<Move<char>> <<override>>
  }

  class XOMinimaxPlayer {
    - opponent_symbol() const : char
    - minimax(sim_board : Board<char>&, depth : int, is_maximizing : bool) const : int
    --
    + XOMinimaxPlayer(name : std::string, symbol : char)
    + choose_move() : std::optional<Move<char>> <<override>>
  }

  class XOConsoleUI {
    + XOConsoleUI()
    + setup_players() : std::array<std::shared_ptr<Player<char>>, 2> <<override>>
    + get_human_move(player : const Player<char>&) : std::optional<Move<char>> <<override>>
  }
}

' =====================================================================
'  TWO APPLICATIONS USING THE SAME XO CLASSES
' =====================================================================
package "Two front-ends, same game logic" {

  class "main.cpp\n(Console app)" as MainCpp <<entry point>> {
    + main()
    + play_xo()
    --
    main(): menu loop
    (1 = Classic X-O, 0 = Exit)
    play_xo(): creates XOConsoleUI and XOBoard,
    ui.setup_players(), then
    GameEngine(board, players, ui).run()
  }

  class "XO-Windows.cpp\n(Win32 GUI app)" as XOWindows <<entry point>> {
    + WinMain()
    + WindowProc()
    + StartGame(hwnd, vsAI)
    + UpdateScreen(hwnd)
    --
    Passes nullptr as the UI
    On button click: submit_move()
    then step_ai()
    Redraws from get_display_matrix()
  }
}

' =====================================================================
'  INDIVIDUAL GAME EXAMPLE (kept from original, NOT required in Task 1)
' =====================================================================
package "Individual game example: SUS (optional - delete if not needed)" {

  class SUSBoard {
    + SUSBoard()
    + update_board(move : const Move<char>&) : bool <<override>>
    + undo_move(move : const Move<char>&) : bool <<override>>
    + is_win(player : const Player<char>&) const : bool <<override>>
    + is_draw(player : const Player<char>&) const : bool <<override>>
    + clone() const : std::unique_ptr<Board<char>> <<override>>
    + get_valid_moves(symbol : char) const : std::vector<Move<char>> <<override>>
    + get_score(sym : char) const : int
  }

  class SUSConsoleUI {
    + SUSConsoleUI()
    + set_board(b : const SUSBoard*) : void
    + setup_players() : std::array<std::shared_ptr<Player<char>>, 2> <<override>>
    + get_human_move(player : const Player<char>&) : std::optional<Move<char>> <<override>>
    + display_board_matrix(matrix : const std::vector<std::vector<char>>&) const : void <<override>>
    + display_final_scores(board : const SUSBoard&) : void
  }
}

' =====================================================================
'  RELATIONSHIPS
' =====================================================================

' --- Inheritance inside the framework ---
Player <|-- RandomPlayer
UI     <|-- ConsoleUI

' --- Inheritance: XO classes (template bound to char) ---
Board     <|-- XOBoard         : <<bind>> T->char
Player    <|-- XOMinimaxPlayer : <<bind>> T->char
ConsoleUI <|-- XOConsoleUI     : <<bind>> T->char

' --- Inheritance: SUS classes ---
Board     <|-- SUSBoard        : <<bind>> T->char
ConsoleUI <|-- SUSConsoleUI    : <<bind>> T->char

' --- GameEngine holds shared_ptrs (aggregation, not composition) ---
GameEngine "1" o-- "1" Board  : holds (shared_ptr)
GameEngine "1" o-- "2" Player : holds (shared_ptr)
GameEngine "1" o-- "0..1" UI  : holds (shared_ptr)\nnullptr in GUI mode
GameEngine ..> GameStatus

' --- Player keeps a NON-owning pointer to the board ---
Player "*" --> "0..1" Board : boardPtr\n(non-owning, read-only)
Player --> PlayerType : type

' --- Move is produced / consumed ---
Board  ..> Move : consumes
Player ..> Move : returns (optional)
UI     ..> Move : returns (optional)
RandomPlayer ..> Board : calls get_valid_moves()

' --- XO specifics ---
XOMinimaxPlayer ..> Board : clone() + undo_move()\n(simulates on a copy)
XOConsoleUI ..> XOMinimaxPlayer : creates
XOConsoleUI ..> RandomPlayer    : creates
XOConsoleUI ..> Player          : creates (HUMAN)

' --- SUS specifics ---
SUSConsoleUI ..> SUSBoard : holds board ptr for scores

' --- The two applications reuse the SAME game classes ---
MainCpp ..> XOBoard     : creates
MainCpp ..> XOConsoleUI : creates +\nsetup_players()
MainCpp ..> GameEngine  : run()

XOWindows ..> XOBoard
XOWindows ..> XOMinimaxPlayer
XOWindows ..> Player
XOWindows ..> GameEngine : submit_move()\nstep_ai()

' =====================================================================
'  NOTES (help the team understand the design)
' =====================================================================
note right of GameEngine
  <b>Final class - never inherited.</b>
  Same engine runs ANY game:
  - Console: run() loops until game over
  - GUI: submit_move() on click,
    then step_ai() for computer turns
  It passes board.get_display_matrix()
  to the UI, so the UI never touches Board.
end note

note bottom of Board
  <b>Open/Closed Principle:</b>
  a new game = a new subclass.
  Only update_board, is_win, is_draw
  are mandatory. The rest are hooks
  (e.g. is_lose for Misere,
  get_display_matrix for Memory,
  undo_move + clone for Minimax).
end note

note bottom of Player
  <b>Player is a concrete class.</b>
  A HUMAN is just Player(name, symbol, HUMAN):
  choose_move() returns nullopt, so the UI
  asks the person for the move.
  RANDOM / AI players override choose_move().
end note

note bottom of ConsoleUI
  Still abstract: setup_players() and
  get_human_move() are left for each game
  (XOConsoleUI, SUSConsoleUI, ...).
end note
@enduml

## Framework Responsibilities

| Class             | Role                                                                                                                                                              |
| ----------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Move<T>`         | Move record: cell (x,y), symbol, optional origin.                                                                                                                 |
| `Board<T>`        | Abstract grid. Pure rules: `update_board`, `is_win(player)`, `is_lose(player)`, `is_draw(player)`, `undo_move`, `clone`, `get_valid_moves`, `get_display_matrix`. |
| `Player<T>`       | Base player: name, symbol, type, non-owning `boardPtr`. `choose_move()` returns `nullopt` for humans.                                                             |
| `RandomPlayer<T>` | Picks a random valid move via `get_valid_moves`.                                                                                                                  |
| `UI<T>`           | Abstract presentation: messages, board render, player setup, human move input.                                                                                    |
| `ConsoleUI<T>`    | Terminal UI: coordinate grid, prompts for name/type (1 Human / 2 Random / 3 AI).                                                                                  |
| `GameEngine<T>`   | `<<final>>` turn controller. Owns board (1), two players (2), UI (1). `submit_move` → `update_board` → check `is_win`/`is_lose`/`is_draw` → flip turn.            |

## How XO Extends the Framework

- **`XO_Board : Board<char>`** — 3×3 grid. Win = 3 rows/cols/2 diagonals. Draw = 9 moves no win.
- **`XOMinimaxPlayer : Player<char>`** — Minimax via `clone`/`update_board`/`undo_move`.
- **`XOConsoleUI : ConsoleUI<char>`** — Locks X/O symbols, prompts name+type.

## How SUS Extends the Framework

- **`SUSBoard : Board<char>`** — 3×3 grid. Counts new S-U-S sequences per move (before vs after). `is_win` true at 9 moves if active player has higher score. `is_draw` true at 9 moves with tied scores. `undo_move` reverts scores.
- **`SUSConsoleUI : ConsoleUI<char>`** — Locks Player S to `'S'`, Player U to `'U'`. Shows live scores after each turn via `display_board_matrix`. Prints final scores at game end.

## Console vs Win32 Version

Same framework + XO/SUS classes, different UI/loop:

|        | Console (`main.cpp`)             | Win32 (`XO-Windows.cpp`)                     |
| ------ | -------------------------------- | -------------------------------------------- |
| UI     | `XOConsoleUI` / `SUSConsoleUI`   | Raw Win32 `WindowProc`; `ui = nullptr`       |
| Loop   | `game.run()` blocking            | Click → `submit_move` → `step_ai()` → redraw |
| Render | `display_board_matrix` to stdout | Buttons from `get_display_matrix()`          |

`submit_move` and `step_ai` are UI-agnostic.

## main.cpp Menu

- `1` → X-O. `2` → SUS. `0` → Exit.
