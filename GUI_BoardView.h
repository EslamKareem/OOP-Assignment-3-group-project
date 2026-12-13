#pragma once
#include "GUI_GameDescriptor.h"
#include <windows.h>
#include <functional>
#include <vector>

namespace gui {

// Reports user intent from the board view. The controller owns the engine.
struct BoardViewCallbacks {
    std::function<void(int row, int col)> onCellClick;
    std::function<void(int col)> onColumnClick;
    std::function<void(int fromRow, int fromCol, int toRow, int toCol)> onSlide;
    std::function<void(int row, int col, char letter)> onLetterClick;
    std::function<void(int row, int col, int number)> onNumberClick;
};

// Generic owner-drawn board view. Knows geometry + input only; rules live in
// the descriptor and the framework board. Double-buffering is handled by the
// caller (this paints into an HDC supplied by the window).
class BoardView {
public:
    BoardView();
    ~BoardView();

    void setBounds(int x, int y, int w, int h);
    void setDescriptor(const GameDescriptor& d);
    void setBoard(const std::vector<std::vector<char>>& matrix);
    void setReduceMotion(bool reduce);
    void setCallbacks(BoardViewCallbacks cb);
    void setCurrentSymbol(char sym);

    void paint(HDC mem);

    bool onLButtonDown(int x, int y);
    void onMouseMove(int x, int y);

    bool tick();

    int boardWidth() const { return boardW_; }
    int boardHeight() const { return boardH_; }

private:
    const GameDescriptor* desc_ = nullptr;
    std::vector<std::vector<char>> matrix_;
    std::vector<std::vector<char>> prevMatrix_;
    RECT rect_;
    int originX_ = 0;
    int originY_ = 0;
    int cellSize_ = 0;
    int boardW_ = 0;
    int boardH_ = 0;
    bool reduceMotion_ = false;
    BoardViewCallbacks cb_;
    char currentSymbol_ = ' ';
    int hoverRow_ = -1;
    int hoverCol_ = -1;
    int selRow_ = -1;
    int selCol_ = -1;
    int animPhase_ = 0;

    bool cellRect(int r, int c, RECT& out) const;
    bool hitTest(int x, int y, int& r, int& c) const;
    bool isPlayable(int r, int c) const;
    bool cellChanged(int r, int c) const;
    void drawPanel(HDC mem) const;
    void drawCell(HDC mem, int r, int c) const;
    void drawMark(HDC mem, int r, int c, char sym, int scalePct) const;
    COLORREF cellBg(int r, int c) const;
};

} // namespace gui
