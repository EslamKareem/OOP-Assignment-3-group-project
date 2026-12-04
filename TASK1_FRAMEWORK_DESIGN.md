# Task 1 — Game Framework Design

## UML Class Diagram (PlantUML)

```plantuml
@startuml
!theme vibrant
class "Move<T>" as Move <<template>> {
  - x : int
  - y : int
  - symbol : T
  - origin : std::optional<std::pair<int,int>>
  --
  + Move(x : int, y : int, symbol : T)
  + Move(x : int, y : int, symbol : T, from_x : int, from_y : int)
  + has_origin() : bool
  + get_origin() : std::optional<std::pair<int,int>>
}

abstract class "Board<T>" as Board <<template>> {
  # rows : int
  # columns : int
  # board : std::vector<std::vector<T>>
  # n_moves : int
  --
  + {abstract} update_board(m : const Move<T>&) : bool
  + {abstract} is_win(player : const Player<T>&) : bool
  + {abstract} is_lose(player : const Player<T>&) : bool
  + {abstract} is_draw(player : const Player<T>&) : bool
  + {abstract} undo_move(m : const Move<T>&) : bool
  + {abstract} clone() : std::unique_ptr<Board<T>>
  + {abstract} get_valid_moves(sym : T) : std::vector<Move<T>>
  + {abstract} get_display_matrix() : std::vector<std::vector<T>>
  + get_board_matrix() : const std::vector<std::vector<T>>&
  + get_rows() : int
  + get_columns() : int
  + get_n_moves() : int
  + get_cell(x : int, y : int) : T
  + in_bounds(x : int, y : int) : bool
  + ~Board()
}

abstract class "Player<T>" as Player <<template>> {
  # name : std::string
  # symbol : T
  # type : PlayerType
  # boardPtr : const Board<T>*
  --
  + {abstract} choose_move() : std::optional<Move<T>>
  + get_name() : std::string
  + get_symbol() : T
  + get_type() : PlayerType
  + set_board_ptr(b : const Board<T>*) : void
  + get_board_ptr() : const Board<T>*
  + ~Player()
}

class "RandomPlayer<T>" as RandomPlayer <<template>> {
  - rng : std::mt19937
  --
  + RandomPlayer(name : std::string, symbol : T)
  + choose_move() : std::optional<Move<T>> <<override>>
}

abstract class "UI<T>" as UI <<template>> {
  --
  + {abstract} display_message(msg : std::string) : void
  + {abstract} display_board_matrix(matrix : const std::vector<std::vector<T>>&) : void
  + {abstract} setup_players() : std::array<std::shared_ptr<Player<T>>, 2>
  + {abstract} get_human_move(player : const Player<T>&) : std::optional<Move<T>>
  + ~UI()
}

class "ConsoleUI<T>" as ConsoleUI <<template>> {
  - cell_width : int
  --
  + ConsoleUI(width : int = 3)
  + display_message(msg : std::string) : void <<override>>
  + display_board_matrix(matrix : const std::vector<std::vector<T>>&) : void <<override>>
  + setup_players() : std::array<std::shared_ptr<Player<T>>, 2> <<override>>
  + get_human_move(player : const Player<T>&) : std::optional<Move<T>> <<override>>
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
  + get_board() : const Board<T>&
  + get_current_player() : const Player<T>&
  + get_status() : GameStatus
  + get_status_message() : std::string
  + submit_move(m : const Move<T>&) : bool
  + step_ai() : bool
  + run() : void
}

package "XO Example" {
  class XO_Board {
    + XOBoard()
    + update_board(m : const Move<char>&) : bool <<override>>
    + undo_move(m : const Move<char>&) : bool <<override>>
    + is_win(player : const Player<char>&) : bool <<override>>
    + is_draw(player : const Player<char>&) : bool <<override>>
    + clone() : std::unique_ptr<Board<char>> <<override>>
    + get_valid_moves(sym : char) : std::vector<Move<char>> <<override>>
  }
  class XOMinimaxPlayer {
    + XOMinimaxPlayer(name : std::string, symbol : char)
    + choose_move() : std::optional<Move<char>> <<override>>
  }
  class XOConsoleUI {
    + XOConsoleUI()
    + setup_players() : std::array<std::shared_ptr<Player<char>>, 2> <<override>>
    + get_human_move(player : const Player<char>&) : std::optional<Move<char>> <<override>>
  }
}

class "SUSBoard" {
  + SUSBoard()
  + update_board(m : const Move<char>&) : bool <<override>>
  + undo_move(m : const Move<char>&) : bool <<override>>
  + is_win(player : const Player<char>&) : bool <<override>>
  + is_draw(player : const Player<char>&) : bool <<override>>
  + clone() : std::unique_ptr<Board<char>> <<override>>
  + get_valid_moves(sym : char) : std::vector<Move<char>> <<override>>
  + get_score(sym : char) : int
}

class "SUSConsoleUI" {
  + SUSConsoleUI()
  + set_board(b : const SUSBoard*) : void
  + setup_players() : std::array<std::shared_ptr<Player<char>>, 2> <<override>>
  + get_human_move(player : const Player<char>&) : std::optional<Move<char>> <<override>>
  + display_board_matrix(matrix : const std::vector<std::vector<char>>&) : void <<override>>
  + display_final_scores(board : const SUSBoard&) : void
}

Player <|-- RandomPlayer
UI     <|-- ConsoleUI
Board        <|-- XO_Board        : <<bind>> T->char
Player       <|-- XOMinimaxPlayer : <<bind>> T->char
ConsoleUI    <|-- XO_UI           : <<bind>> T->char
Board        <|-- SUSBoard        : <<bind>> T->char
ConsoleUI    <|-- SUSConsoleUI    : <<bind>> T->char

GameEngine "1" *-- "1"    Board  : owns (shared_ptr)
GameEngine "1" *-- "2"    Player : owns (shared_ptr)
GameEngine "1" *-- "1"    UI     : owns (shared_ptr)

Board  ..> Move : consumes / produces
Player ..> Move : returns (optional)
UI     ..> Move : returns
UI     ..> Board : reads
SUSConsoleUI ..> SUSBoard : holds boardPtr for scores
@enduml
```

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
