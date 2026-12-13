#include "GUI_BoardView.h"
#include "GUI_Theme.h"
#include <algorithm>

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
}

void BoardView::setBoard(const std::vector<std::vector<char>>& matrix) {
    prevMatrix_ = matrix_;
    matrix_ = matrix;
    animPhase_ = reduceMotion_ ? 0 : 100;
}

void BoardView::setReduceMotion(bool reduce) { reduceMotion_ = reduce; }
void BoardView::setCallbacks(BoardViewCallbacks cb) { cb_ = cb; }
void BoardView::setCurrentSymbol(char sym) { currentSymbol_ = sym; }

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

COLORREF BoardView::cellBg(int r, int c) const {
    if (!isPlayable(r, c)) return gui::C_INVALID;
    if (r == hoverRow_ && c == hoverCol_) return gui::C_CELL;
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

    if (animPhase_ < 100) {
        animPhase_ += 10;
        if (animPhase_ > 100) animPhase_ = 100;
    }
}

void BoardView::drawCell(HDC mem, int r, int c) const {
    RECT cell{};
    if (!cellRect(r, c, cell)) return;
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
    int scale = cellChanged(r, c) && !reduceMotion_ ? animPhase_ : 100;
    if (sym != 32) drawMark(mem, r, c, sym, scale);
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

bool BoardView::onLButtonDown(int x, int y) {
    if (!desc_ || !cb_.onCellClick) return false;
    int r = -1, c = -1;
    if (!hitTest(x, y, r, c)) return false;
    if (!isPlayable(r, c)) return false;
    cb_.onCellClick(r, c);
    return true;
}

void BoardView::onMouseMove(int x, int y) {
    if (!desc_) return;
    int r = -1, c = -1;
    bool hit = hitTest(x, y, r, c);
    int nh = hit ? r : -1;
    int nc = hit ? c : -1;
    if (nh != hoverRow_ || nc != hoverCol_) {
        hoverRow_ = nh;
        hoverCol_ = nc;
    }
}

bool BoardView::tick() {
    if (animPhase_ < 100) {
        animPhase_ += 12;
        if (animPhase_ > 100) animPhase_ = 100;
        return true;
    }
    return false;
}

} // namespace gui
