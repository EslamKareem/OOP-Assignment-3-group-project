#pragma once
#include "GUI_GameDescriptor.h"
#include <windows.h>
#include <functional>
#include <vector>
#include <utility>

namespace gui {

struct BoardViewCallbacks {
    std::function<void(int row, int col)> onCellClick;
    std::function<void(int col)> onColumnClick;
    std::function<void(int fromRow, int fromCol, int toRow, int toCol)> onSlide;
    std::function<void(int row, int col, char letter)> onLetterPick;
    std::function<void(int row, int col, int number)> onNumberPick;
    // Slide: return legal targets for the selected piece (r,c).
    std::function<std::vector<std::pair<int,int>>(int r, int c)> getLegalTargets;
};

enum class InputPhase { IDLE, PICK_TARGET, PICK_LETTER, PICK_NUMBER, PICK_CELL };

struct DropAnim {
    bool active = false;
    int col = 0;
    int targetRow = 0;
    int curRow = 0;
    char sym = 32;
    int pct = 0;
};

// Generic owner-drawn board view. Geometry + input only; rules live in the
// descriptor and framework board. Caller double-buffers (paints into mem).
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
    void setAvailableNumbers(const std::vector<int>& nums);

    // Start a Four-in-a-row drop animation (col, landed row).
    void startDropAnim(int col, int landedRow, char sym);
    // Invalid-move shake.
    void startShake();
    // Game-over board flash.
    void startFlash();

    // Paint the board (+ picker overlays) into mem.
    void paint(HDC mem);

    bool onLButtonDown(int x, int y);
    void onMouseMove(int x, int y);
    // ~16 ms tick. Returns true while any animation is running.
    bool tick();

    int boardWidth() const { return boardW_; }
    int boardHeight() const { return boardH_; }
    bool animating() const {
        return dropAnim_.active || dropAnim_.pct < 100 ||
               inputPhase_ != InputPhase::IDLE ||
               hoverFade_ < 100 || popAnim_ < 100 ||
               shakeActive_ || flashActive_;
    }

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
    char currentSymbol_ = 32;
    std::vector<int> availNums_;

    InputPhase inputPhase_ = InputPhase::IDLE;
    int selRow_ = -1;
    int selCol_ = -1;
    int pendRow_ = -1;
    int pendCol_ = -1;
    int pendNum_ = 0;
    int hoverCol_ = -1;
    std::vector<std::pair<int,int>> legalTargets_;
    DropAnim dropAnim_;

    // Animation state (all 0..100 progress).
    int hoverR_ = -1;
    int hoverC_ = -1;
    int hoverFade_ = 100;
    int popAnim_ = 100;
    bool shakeActive_ = false;
    int shakePct_ = 0;
    bool flashActive_ = false;
    int flashPct_ = 0;

    bool cellRect(int r, int c, RECT& out) const;
    bool hitTest(int x, int y, int& r, int& c) const;
    bool isPlayable(int r, int c) const;
    bool cellChanged(int r, int c) const;
    bool isOwnPiece(int r, int c) const;
    COLORREF cellBg(int r, int c) const;
    COLORREF blendColor(COLORREF a, COLORREF b, int pct) const;
    int shakeOffsetX() const;
    COLORREF flashBorder() const;

    void drawPanel(HDC mem) const;
    void drawCell(HDC mem, int r, int c) const;
    void drawMark(HDC mem, int r, int c, char sym, int scalePct) const;
    void drawPicker(HDC mem);
    void drawDropMark(HDC mem) const;
    void finishDrop();
    void resetInput();
};

} // namespace gui
