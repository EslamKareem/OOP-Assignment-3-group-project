#include "GUI_BoardView.h"
#include "GUI_Theme.h"
#include <algorithm>
#include <cmath>

namespace gui {

BoardView::BoardView() {}
BoardView::~BoardView() {}

void BoardView::setBounds(int x, int y, int w, int h) {
    rect_.left = x; rect_.top = y; rect_.right = x + w; rect_.bottom = y + h;
    if (!desc_) return;
    int cols = desc_->columns();
    int rows = desc_->rows();
    cellSize_ = std::min(w / cols, h / rows);
    if (cellSize_ < 1) cellSize_ = 1;
    boardW_ = cols * cellSize_;
    boardH_ = rows * cellSize_;
    originX_ = x + (w - boardW_) / 2;
    originY_ = y + (h - boardH_) / 2;
}

void BoardView::setDescriptor(const GameDescriptor& d) {
    desc_ = &d;
    matrix_.assign(d.rows(), std::vector<char>(d.columns(), 32));
    prevMatrix_ = matrix_;
    setBounds(rect_.left, rect_.top, rect_.right - rect_.left,
              rect_.bottom - rect_.top);
    resetInput();
}

void BoardView::setBoard(const std::vector<std::vector<char>>& matrix) {
    prevMatrix_ = matrix_;
    matrix_ = matrix;
    popAnim_ = reduceMotion_ ? 100 : 0;
}

void BoardView::setReduceMotion(bool reduce) {
    reduceMotion_ = reduce;
    if (reduce) {
        hoverFade_ = 100; popAnim_ = 100;
        shakeActive_ = false; flashActive_ = false;
    }
}
void BoardView::setCallbacks(BoardViewCallbacks cb) { cb_ = cb; }
void BoardView::setCurrentSymbol(char sym) { currentSymbol_ = sym; }
void BoardView::setAvailableNumbers(const std::vector<int>& nums) { availNums_ = nums; }

void BoardView::startDropAnim(int col, int landedRow, char sym) {
    dropAnim_.active = true;
    dropAnim_.col = col;
    dropAnim_.targetRow = landedRow;
    dropAnim_.curRow = 0;
    dropAnim_.sym = sym;
    dropAnim_.pct = 0;
}

bool BoardView::cellRect(int r, int c, RECT& out) const {
    if (!desc_) return false;
    out.left = originX_ + c * cellSize_;
    out.top = originY_ + r * cellSize_;
    out.right = out.left + cellSize_;
    out.bottom = out.top + cellSize_;
    return true;
}

bool BoardView::hitTest(int x, int y, int& r, int& c) const {
    if (!desc_) return false;
    if (x < originX_ || x >= originX_ + boardW_) return false;
    if (y < originY_ || y >= originY_ + boardH_) return false;
    c = (x - originX_) / cellSize_;
    r = (y - originY_) / cellSize_;
    return r >= 0 && r < desc_->rows() && c >= 0 && c < desc_->columns();
}

bool BoardView::isPlayable(int r, int c) const {
    if (!desc_) return false;
    auto cells = desc_->playableCells();
    if (cells.empty()) return true;
    for (auto& p : cells)
        if (p.first == r && p.second == c) return true;
    return false;
}

bool BoardView::cellChanged(int r, int c) const {
    if (r < 0 || r >= (int)matrix_.size() || c < 0 ||
        c >= (int)matrix_[0].size())
        return false;
    return prevMatrix_[r][c] != matrix_[r][c];
}

bool BoardView::isOwnPiece(int r, int c) const {
    if (r < 0 || r >= (int)matrix_.size() || c < 0 ||
        c >= (int)matrix_[0].size()) return false;
    return matrix_[r][c] == currentSymbol_;
}

COLORREF BoardView::cellBg(int r, int c) const {
    if (!isPlayable(r, c)) return gui::C_INVALID;
    if (r == selRow_ && c == selCol_) return gui::C_GOLD;
    bool target = false;
    for (auto& t : legalTargets_)
        if (t.first == r && t.second == c) { target = true; break; }
    if (target) return gui::C_PLAYER1;
    if (desc_->moveMode() == MoveMode::ColumnClick && c == hoverCol_)
        return gui::C_HOVER;
    if (r == hoverR_ && c == hoverC_)
        return blendColor(gui::C_CELL, gui::C_HOVER, hoverFade_ * 40 / 100);
    return gui::C_CELL;
}
void BoardView::paint(HDC mem) {
    if (!desc_) return;
    HBRUSH panelBrush = CreateSolidBrush(gui::C_PANEL);
    FillRect(mem, &rect_, panelBrush);
    DeleteObject(panelBrush);
    HPEN borderPen = CreatePen(PS_SOLID, 1, gui::C_BORDER);
    HPEN oldPen = (HPEN)SelectObject(mem, borderPen);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, rect_.left, rect_.top, rect_.right, rect_.bottom, 12, 12);
    SelectObject(mem, oldPen);
    DeleteObject(borderPen);

    RECT shadow = rect_;
    shadow.left += 3; shadow.top += 3; shadow.right += 3; shadow.bottom += 3;
    HBRUSH shadowBrush = CreateSolidBrush(gui::C_CELL_SHADOW);
    SelectObject(mem, GetStockObject(NULL_PEN));
    FillRect(mem, &shadow, shadowBrush);
    DeleteObject(shadowBrush);

    for (int r = 0; r < desc_->rows(); ++r)
        for (int c = 0; c < desc_->columns(); ++c)
            drawCell(mem, r, c);

    drawDropMark(mem);

    if (inputPhase_ != InputPhase::IDLE) drawPicker(mem);
}

void BoardView::finishDrop() {
    dropAnim_.active = false;
    dropAnim_.curRow = dropAnim_.targetRow;
}

void BoardView::drawCell(HDC mem, int r, int c) const {
    RECT cell{};
    if (!cellRect(r, c, cell)) return;
    if (dropAnim_.active && c == dropAnim_.col && r == dropAnim_.targetRow)
        return;
    COLORREF bg = cellBg(r, c);
    HBRUSH bgBrush = CreateSolidBrush(bg);
    FillRect(mem, &cell, bgBrush);
    DeleteObject(bgBrush);

    HPEN pen = CreatePen(PS_SOLID, gui::CELL_BORDER, gui::C_BORDER);
    HPEN oldPen = (HPEN)SelectObject(mem, pen);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, cell.left, cell.top, cell.right, cell.bottom, 6, 6);
    SelectObject(mem, oldPen);
    DeleteObject(pen);

    char sym = matrix_[r][c];
    if (sym != 32) drawMark(mem, r, c, sym, 100);
}

void BoardView::drawMark(HDC mem, int r, int c, char sym, int scalePct) const {
    RECT cell{};
    if (!cellRect(r, c, cell)) return;
    int pad = cellSize_ / 5;
    RECT mark{
        cell.left + pad, cell.top + pad,
        cell.right - pad, cell.bottom - pad
    };

    COLORREF color = (sym == desc_->symbols()[0]) ? gui::C_PLAYER1 : gui::C_PLAYER2;
    if (scalePct < 100 && scalePct > 0) {
        int cx = mark.right - mark.left;
        int cy = mark.bottom - mark.top;
        int sc = cx * scalePct / 100;
        int sy = cy * scalePct / 100;
        mark.left += (cx - sc) / 2;
        mark.top += (cy - sy) / 2;
        mark.right = mark.left + sc;
        mark.bottom = mark.top + sy;
    }

    HFONT font = CreateFontW(mark.bottom - mark.top, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(mem, font);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, color);
    wchar_t ch[2] = { (wchar_t)sym, 0 };
    DrawTextW(mem, ch, 1, &mark, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mem, oldFont);
    DeleteObject(font);
}

void BoardView::drawDropMark(HDC mem) const {
    if (!dropAnim_.active) return;
    int animR = dropAnim_.targetRow * dropAnim_.pct / 100;
    if (animR > dropAnim_.targetRow) animR = dropAnim_.targetRow;
    RECT cell{};
    if (!cellRect(animR, dropAnim_.col, cell)) return;
    int pad = cellSize_ / 5;
    RECT mark{
        cell.left + pad, cell.top + pad,
        cell.right - pad, cell.bottom - pad
    };

    COLORREF color = (dropAnim_.sym == desc_->symbols()[0]) ? gui::C_PLAYER1 : gui::C_PLAYER2;
    HFONT font = CreateFontW(mark.bottom - mark.top, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(mem, font);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, color);
    wchar_t ch[2] = { (wchar_t)dropAnim_.sym, 0 };
    DrawTextW(mem, ch, 1, &mark, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mem, oldFont);
    DeleteObject(font);
}

void BoardView::drawPicker(HDC mem) {
    if (!desc_) return;
    MoveMode mm = desc_->moveMode();
    if (mm != MoveMode::LetterPick && mm != MoveMode::NumberPick) return;

    int stripH = cellSize_ + 12;
    int y0 = rect_.bottom - stripH;
    if (y0 < rect_.top + boardH_ + 4) y0 = rect_.top + boardH_ + 4;
    RECT strip{ rect_.left, y0, rect_.right, y0 + stripH };
    HBRUSH b = CreateSolidBrush(gui::C_PANEL);
    FillRect(mem, &strip, b);
    DeleteObject(b);
    HPEN p = CreatePen(PS_SOLID, 1, gui::C_BORDER);
    HPEN op = (HPEN)SelectObject(mem, p);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, strip.left, strip.top, strip.right, strip.bottom, 6, 6);
    SelectObject(mem, op);
    DeleteObject(p);

    int count = 0;
    if (mm == MoveMode::LetterPick) count = 26;
    else count = (int)availNums_.size();
    if (count == 0) return;
    int gap = 8;
    int totalW = count * (cellSize_ + gap) - gap;
    int x0 = rect_.left + (rect_.right - rect_.left - totalW) / 2;
    if (x0 < rect_.left) x0 = rect_.left;

    for (int i = 0; i < count; ++i) {
        char ch;
        if (mm == MoveMode::LetterPick) ch = (char)(65 + i);
        else ch = (char)(48 + availNums_[i]);
        RECT chip{ x0 + i * (cellSize_ + gap), y0 + 6,
                    x0 + i * (cellSize_ + gap) + cellSize_, y0 + 6 + cellSize_ };
        bool highlighted = (mm == MoveMode::NumberPick && pendNum_ == availNums_[i]);
        HBRUSH cb = CreateSolidBrush(highlighted ? gui::C_GOLD : gui::C_CELL);
        FillRect(mem, &chip, cb);
        DeleteObject(cb);
        HPEN cp = CreatePen(PS_SOLID, 1, gui::C_BORDER);
        HPEN ocp = (HPEN)SelectObject(mem, cp);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, chip.left, chip.top, chip.right, chip.bottom, 4, 4);
        SelectObject(mem, ocp);
        DeleteObject(cp);

        HFONT font = CreateFontW(cellSize_ * 2 / 3, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT of = (HFONT)SelectObject(mem, font);
        SetBkMode(mem, TRANSPARENT);
        SetTextColor(mem, gui::C_TEXT);
        wchar_t wc[2] = { (wchar_t)ch, 0 };
        DrawTextW(mem, wc, 1, &chip, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mem, of);
        DeleteObject(font);
    }
}

bool BoardView::onLButtonDown(int x, int y) {
    if (!desc_) return false;
    int r = -1, c = -1;
    bool hit = hitTest(x, y, r, c);
    MoveMode mm = desc_->moveMode();

    // Number picker: pick a chip first.
    if (mm == MoveMode::NumberPick && inputPhase_ == InputPhase::IDLE) {
        int stripH = cellSize_ + 12;
        int y0 = rect_.bottom - stripH;
        if (y0 < rect_.top + boardH_ + 4) y0 = rect_.top + boardH_ + 4;
        int count = (int)availNums_.size();
        if (count > 0) {
            int gap = 8;
            int totalW = count * (cellSize_ + gap) - gap;
            int x0 = rect_.left + (rect_.right - rect_.left - totalW) / 2;
            if (x0 < rect_.left) x0 = rect_.left;
            for (int i = 0; i < count; ++i) {
                RECT chip{ x0 + i * (cellSize_ + gap), y0 + 6,
                            x0 + i * (cellSize_ + gap) + cellSize_, y0 + 6 + cellSize_ };
                if (x >= chip.left && x < chip.right && y >= chip.top && y < chip.bottom) {
                    pendNum_ = availNums_[i];
                    inputPhase_ = InputPhase::PICK_CELL;
                    return true;
                }
            }
        }
        return true;
    }

    // Letter picker: pick cell first.
    if (mm == MoveMode::LetterPick && inputPhase_ == InputPhase::IDLE) {
        if (!hit || !isPlayable(r, c)) return false;
        pendRow_ = r; pendCol_ = c;
        inputPhase_ = InputPhase::PICK_LETTER;
        return true;
    }

    // Letter picker second phase: pick a letter chip.
    if (mm == MoveMode::LetterPick && inputPhase_ == InputPhase::PICK_LETTER) {
        int stripH = cellSize_ + 12;
        int y0 = rect_.bottom - stripH;
        if (y0 < rect_.top + boardH_ + 4) y0 = rect_.top + boardH_ + 4;
        int gap = 8;
        int count = 26;
        int totalW = count * (cellSize_ + gap) - gap;
        int x0 = rect_.left + (rect_.right - rect_.left - totalW) / 2;
        if (x0 < rect_.left) x0 = rect_.left;
        for (int i = 0; i < 26; ++i) {
            RECT chip{ x0 + i * (cellSize_ + gap), y0 + 6,
                        x0 + i * (cellSize_ + gap) + cellSize_, y0 + 6 + cellSize_ };
            if (x >= chip.left && x < chip.right && y >= chip.top && y < chip.bottom) {
                char letter = (char)(65 + i);
                if (cb_.onLetterPick) cb_.onLetterPick(pendRow_, pendCol_, letter);
                resetInput();
                return true;
            }
        }
        return true;
    }

    // Number picker second phase: pick a cell.
    if (mm == MoveMode::NumberPick && inputPhase_ == InputPhase::PICK_CELL) {
        if (!hit || !isPlayable(r, c)) return false;
        if (cb_.onNumberPick) cb_.onNumberPick(r, c, pendNum_);
        resetInput();
        return true;
    }

    // Slide: select a piece, then a target.
    if (mm == MoveMode::Slide) {
        if (inputPhase_ == InputPhase::IDLE) {
            if (!hit || !isPlayable(r, c) || !isOwnPiece(r, c)) return false;
            selRow_ = r; selCol_ = c;
            if (cb_.getLegalTargets) legalTargets_ = cb_.getLegalTargets(r, c);
            inputPhase_ = InputPhase::PICK_TARGET;
            return true;
        } else if (inputPhase_ == InputPhase::PICK_TARGET) {
            if (!hit) { resetInput(); return true; }
            for (auto& t : legalTargets_) {
                if (t.first == r && t.second == c) {
                    if (cb_.onSlide) cb_.onSlide(selRow_, selCol_, r, c);
                    resetInput();
                    return true;
                }
            }
            resetInput();
            return true;
        }
    }

    // ColumnClick: click a column.
    if (mm == MoveMode::ColumnClick) {
        if (!hit || !isPlayable(r, c)) return false;
        if (cb_.onColumnClick) cb_.onColumnClick(c);
        return true;
    }

    // SingleCell: click a cell.
    if (mm == MoveMode::SingleCell) {
        if (!hit || !isPlayable(r, c)) return false;
        if (cb_.onCellClick) cb_.onCellClick(r, c);
        return true;
    }

    return false;
}

void BoardView::onMouseMove(int x, int y) {
    if (!desc_) return;
    MoveMode mm = desc_->moveMode();
    if (mm == MoveMode::ColumnClick) {
        int r = -1, c = -1;
        if (hitTest(x, y, r, c) && isPlayable(r, c)) hoverCol_ = c;
        else hoverCol_ = -1;
    } else {
        hoverCol_ = -1;
    }
}

void BoardView::resetInput() {
    inputPhase_ = InputPhase::IDLE;
    selRow_ = -1; selCol_ = -1;
    pendRow_ = -1; pendCol_ = -1; pendNum_ = 0;
    legalTargets_.clear();
}

bool BoardView::tick() {
    if (dropAnim_.active && dropAnim_.pct < 100) {
        dropAnim_.pct += 16;
        if (dropAnim_.pct > 100) dropAnim_.pct = 100;
        if (dropAnim_.pct == 100) finishDrop();
        return true;
    }
    return inputPhase_ != InputPhase::IDLE;
}

void BoardView::startShake() {
    if (reduceMotion_) return;
    shakeActive_ = true;
    shakePct_ = 0;
}

void BoardView::startFlash() {
    if (reduceMotion_) return;
    flashActive_ = true;
    flashPct_ = 0;
}
COLORREF BoardView::blendColor(COLORREF a, COLORREF b, int pct) const {
    int ar = (BYTE)(a), ag = (BYTE)(a >> 8), ab = (BYTE)(a >> 16);
    int br = (BYTE)(b), bg = (BYTE)(b >> 8), bb = (BYTE)(b >> 16);
    int r = ar + (br - ar) * pct / 100;
    int g = ag + (bg - ag) * pct / 100;
    int bl = ab + (bb - ab) * pct / 100;
    return RGB(r, g, bl);
}
int BoardView::shakeOffsetX() const {
    if (!shakeActive_) return 0;
    // damped sine: 3 oscillations across shakePct_ 0..100
    double t = shakePct_ / 100.0;
    double amp = (1.0 - t) * cellSize_ * 0.15;
    return (int)(amp * sin(t * 3 * 3.14159265 * 2));
}
COLORREF BoardView::flashBorder() const {
    if (!flashActive_) return gui::C_BORDER;
    // alternate border gold / normal across flashPct_
    return (flashPct_ / 25) % 2 == 0 ? gui::C_GOLD : gui::C_BORDER;
}

} // namespace gui
