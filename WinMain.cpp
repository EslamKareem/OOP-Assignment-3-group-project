#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <memory>
#include <string>
#include <vector>
#include <array>
#include <sstream>
#include <algorithm>
#include <thread>
#include <atomic>
#include <optional>
#include <chrono>

#include "BoardGame_Framework.h"
#include "GUI_Theme.h"
#include "GUI_GameDescriptor.h"
#include "GUI_GameDescriptors.h"
#include "GUI_BoardView.h"

using namespace gui;

enum class Screen { Reference, Play, Settings };

constexpr int SIDEBAR_W = 300;
constexpr int HEADER_H = 104;
constexpr int PAD = gui::PANEL_PAD;

constexpr UINT_PTR AI_TIMER_ID = 1;
constexpr UINT_PTR TICK_TIMER_ID = 2;

enum ActionId {
    ACT_BACK = 3001,
    ACT_RESTART = 3002,
    ACT_SETTINGS = 3003,
    ACT_NEW_GAME = 3004,
    ACT_RESET = 3005,
    ACT_CONTINUE = 3006,
    ACT_RULES = 3007,
    ACT_TOGGLE_MOTION = 3008,
    ACT_TYPE_P1_HUMAN = 3100,
    ACT_TYPE_P1_RANDOM = 3101,
    ACT_TYPE_P1_AI = 3102,
    ACT_TYPE_P2_HUMAN = 3110,
    ACT_TYPE_P2_RANDOM = 3111,
    ACT_TYPE_P2_AI = 3112,
};

struct ClickRegion { int action; RECT rect; };

struct BackBuffer {
    HDC dc = nullptr;
    HBITMAP bmp = nullptr;
    HBITMAP old = nullptr;
    int w = 0;
    int h = 0;
    static void ensure(BackBuffer& b, HDC refDC, int w, int h) {
        if (b.dc && b.w == w && b.h == h) return;
        if (b.dc) { SelectObject(b.dc, b.old); DeleteObject(b.bmp); DeleteDC(b.dc); }
        b.dc = CreateCompatibleDC(refDC);
        b.bmp = CreateCompatibleBitmap(refDC, w, h);
        b.old = (HBITMAP)SelectObject(b.dc, b.bmp);
        b.w = w; b.h = h;
    }
    static void release(BackBuffer& b) {
        if (b.dc) { SelectObject(b.dc, b.old); DeleteObject(b.bmp); DeleteDC(b.dc); }
        b.dc = nullptr; b.bmp = nullptr; b.old = nullptr; b.w = 0; b.h = 0;
    }
};

struct AppState {
    HINSTANCE hinst = nullptr;
    HWND hwnd = nullptr;
    Screen screen = Screen::Reference;
    std::vector<std::shared_ptr<GameDescriptor>> games;
    size_t selectedGame = 0;
    std::unique_ptr<bgf::GameEngine<char>> engine;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players{ nullptr, nullptr };
    std::shared_ptr<GameDescriptor> curDesc;
    BoardView boardView;
    CachedGDI gdi;
    BackBuffer bb;
    HFONT fontTitle = nullptr;
    HFONT fontBig = nullptr;
    HFONT fontNormal = nullptr;
    HFONT fontSmall = nullptr;
    std::string p1Name = "Player 1";
    std::string p2Name = "Player 2";
    int p1Score = 0;
    int p2Score = 0;
    int p1Type = 0;
    int p2Type = 0;
    int hoverRow = -1;
    int hoverCard = -1;
    bool reduceMotion = false;
    std::string statusText;
    bool statusRed = false;
    bool gameOverShown = false;
    bool aiThinking = false;
    std::atomic<bool> aiReady{false};
    std::optional<bgf::Move<char>> aiPendingMove;
    std::thread aiThread;
    bool showPaintMs = false;
    double lastPaintMs = 0.0;
    std::vector<ClickRegion> regions;
};

static AppState* GetState(HWND hwnd) {
    return reinterpret_cast<AppState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
}

static void invalidateWhole(HWND hwnd) {
    InvalidateRect(hwnd, nullptr, FALSE);
}

static void BuildGameList(AppState* s) {
    s->games.clear();
    s->games.push_back(std::make_shared<SusDescriptor>());
    s->games.push_back(std::make_shared<MisereDescriptor>());
    s->games.push_back(std::make_shared<FiveDescriptor>());
    s->games.push_back(std::make_shared<ObsDescriptor>());
    s->games.push_back(std::make_shared<InfinityDescriptor>());
    s->games.push_back(std::make_shared<PyramidDescriptor>());
    s->games.push_back(std::make_shared<DiamondDescriptor>());
    s->games.push_back(std::make_shared<FourInARowDescriptor>());
    s->games.push_back(std::make_shared<WordDescriptor>());
    s->games.push_back(std::make_shared<NumDescriptor>());
    s->games.push_back(std::make_shared<FourDescriptor>());
}

// Image 2 sidebar badges (order: SUS, Misere, 5x5, Obstacles, Infinity,
// Pyramid, Diamond, Four in a Row, Word, Numerical, 4x4).
static void SidebarBadge(size_t index, std::wstring& text, COLORREF& bg) {
    switch (index) {
    case 0:  text = L"Scoring";   bg = C_HOVER; break;             // SUS (cyan)
    case 1:  text = L"Inverse";   bg = RGB(0xB3, 0x88, 0xFF); break; // Misere (purple)
    case 2:  text = L"5x5 Grid";  bg = C_GOLD; break;              // 5x5 (amber)
    case 3:  text = L"6x6 Grid";  bg = RGB(0x70, 0x80, 0x90); break; // Obstacles (slate)
    case 4:  text = L"Dynamic";   bg = RGB(0x3B, 0x82, 0xF6); break; // Infinity (blue)
    case 5:  text = L"Pyramid";   bg = RGB(0x3D, 0xDC, 0x97); break; // Pyramid (green)
    case 6:  text = L"Diamond";   bg = RGB(0x22, 0xD3, 0xEE); break; // Diamond (teal)
    case 7:  text = L"6x7 Gravity"; bg = C_PLAYER2; break;         // Four in a Row (red)
    case 8:  text = L"Vocabulary";bg = RGB(0xF4, 0x72, 0xB6); break; // Word (pink)
    case 9:  text = L"Math";      bg = C_GOLD; break;              // Numerical (amber)
    case 10: text = L"Sliding";   bg = RGB(0x63, 0x66, 0xF1); break; // 4x4 (indigo)
    default: text = L"Game";      bg = C_MUTED; break;
    }
}

static bgf::PlayerType ToPlayerType(int t) {
    if (t == 0) return bgf::PlayerType::HUMAN;
    if (t == 1) return bgf::PlayerType::RANDOM;
    return bgf::PlayerType::AI;
}

// Engine exposes current_turn privately; derive index from current symbol vs
// symbols()[0]. After submit_move with WIN/LOSE the turn does NOT switch, so
// current player == winner (WIN) or loser (LOSE).
static int CurPlayerIndex(const bgf::GameEngine<char>& e, const std::array<char,2>& syms) {
    return (e.get_current_player().get_symbol() == syms[0]) ? 0 : 1;
}

static void CreateFonts(AppState* s) {
    s->fontTitle = CreateFontW(-30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    s->fontBig = CreateFontW(-20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    s->fontNormal = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    s->fontSmall = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
}

static void DestroyFonts(AppState* s) {
    if (s->fontTitle) DeleteObject(s->fontTitle);
    if (s->fontBig) DeleteObject(s->fontBig);
    if (s->fontNormal) DeleteObject(s->fontNormal);
    if (s->fontSmall) DeleteObject(s->fontSmall);
}

static void AddRegion(AppState* s, int action, RECT r) {
    s->regions.push_back({action, r});
}

static void DrawTextW2(HDC mem, const std::wstring& t, RECT r, HFONT f, COLORREF col, UINT fmt) {
    HFONT of = (HFONT)SelectObject(mem, f);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, col);
    DrawTextW(mem, t.c_str(), (int)t.size(), &r, fmt);
    SelectObject(mem, of);
}

static void ToWide(std::wstring& w, const std::string& a) {
    if (a.empty()) { w.clear(); return; }
    int n = MultiByteToWideChar(CP_UTF8, 0, a.c_str(), (int)a.size(), nullptr, 0);
    w.resize(n);
    MultiByteToWideChar(CP_UTF8, 0, a.c_str(), (int)a.size(), &w[0], n);
}

static std::wstring S(const std::string& a) { std::wstring w; ToWide(w, a); return w; }

static void FillRectColor(HDC mem, const RECT* r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(mem, r, b);
    DeleteObject(b);
}

static void FillRounded(HDC mem, RECT r, COLORREF color, int rad) {
    HBRUSH b = CreateSolidBrush(color);
    HPEN oldp = (HPEN)SelectObject(mem, GetStockObject(NULL_PEN));
    HBRUSH oldb = (HBRUSH)SelectObject(mem, b);
    RoundRect(mem, r.left, r.top, r.right, r.bottom, rad, rad);
    SelectObject(mem, oldb);
    SelectObject(mem, oldp);
    DeleteObject(b);
}

static void DrawButton(AppState* s, HDC mem, const RECT& r, const std::wstring& label, HFONT f, bool hover) {
    FillRect(mem, &r, hover ? s->gdi.brushCellHover : s->gdi.brushCell);
    HPEN p = (HPEN)SelectObject(mem, hover ? s->gdi.penHover : s->gdi.penBorder);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, r.left, r.top, r.right, r.bottom, 6, 6);
    SelectObject(mem, p);
    DrawTextW2(mem, label, r, f, C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// Mini board glyph drawn from the game's real initial display matrix.
static void DrawBoardGlyph(HDC mem, RECT r, const GameDescriptor& d, CachedGDI& g) {
    auto board = d.makeBoard();
    if (!board) return;
    auto matrix = board->get_display_matrix();
    auto syms = d.symbols();
    int rows = d.rows(), cols = d.columns();
    int cell = std::min((r.right - r.left) / std::max(cols, 1), (r.bottom - r.top) / std::max(rows, 1));
    if (cell < 2) cell = 2;
    int gw = cell * cols, gh = cell * rows;
    int ox = r.left + ((r.right - r.left) - gw) / 2;
    int oy = r.top + ((r.bottom - r.top) - gh) / 2;
    auto cells = d.playableCells();
    for (int rr = 0; rr < rows; ++rr) {
        for (int cc = 0; cc < cols; ++cc) {
            bool playable = cells.empty();
            for (auto& p : cells) if (p.first == rr && p.second == cc) { playable = true; break; }
            RECT cr{ ox + cc * cell, oy + rr * cell, ox + cc * cell + cell, oy + rr * cell + cell };
            FillRect(mem, &cr, playable ? g.brushCell : g.brushInvalid);
            HPEN old = (HPEN)SelectObject(mem, g.penCellBorder);
            SelectObject(mem, GetStockObject(NULL_BRUSH));
            Rectangle(mem, cr.left, cr.top, cr.right, cr.bottom);
            SelectObject(mem, old);
            char sym = (rr < (int)matrix.size() && cc < (int)matrix[rr].size()) ? matrix[rr][cc] : 32;
            if (sym != 32) {
                COLORREF col = (sym == syms[0]) ? C_PLAYER1 : C_PLAYER2;
                int pad = cell / 5;
                RECT m{ cr.left + pad, cr.top + pad, cr.right - pad, cr.bottom - pad };
                SetBkMode(mem, TRANSPARENT);
                SetTextColor(mem, col);
                HFONT f = g.getFont(m.bottom - m.top);
                HFONT of = (HFONT)SelectObject(mem, f);
                wchar_t ch[2] = { (wchar_t)sym, 0 };
                DrawTextW(mem, ch, 1, &m, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(mem, of);
            }
        }
    }
}

// Two colored player chips (P1 sym, P2 sym).
static void DrawPlayerChips(HDC mem, RECT r, const GameDescriptor& d, CachedGDI& g) {
    auto syms = d.symbols();
    COLORREF cols[2] = { C_PLAYER1, C_PLAYER2 };
    int chipW = (r.right - r.left - 8) / 2;
    int chipH = r.bottom - r.top;
    for (int i = 0; i < 2; ++i) {
        RECT chip{ r.left + i * (chipW + 8), r.top, r.left + i * (chipW + 8) + chipW, r.bottom };
        FillRounded(mem, chip, cols[i], 6);
        SetBkMode(mem, TRANSPARENT);
        SetTextColor(mem, C_BACKGROUND);
        HFONT f = g.getFont(std::max(8, chipH - 4));
        HFONT of = (HFONT)SelectObject(mem, f);
        wchar_t ch[2] = { (wchar_t)syms[i], 0 };
        DrawTextW(mem, ch, 1, &chip, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mem, of);
    }
}

static void DrawSidebar(AppState* s, HDC mem, RECT r) {
    s->regions.clear();
    FillRectColor(mem, &r, C_PANEL);
    int yy = PAD;
    DrawTextW2(mem, L"FCAI BOARD GAME SUITE", { r.left + PAD, yy, r.right - PAD, yy + 30 }, s->fontBig, C_TEXT, DT_LEFT | DT_SINGLELINE);
    yy += 38;
    DrawTextW2(mem, L"Game Selector", { r.left + PAD, yy, r.right - PAD, yy + 22 }, s->fontNormal, C_MUTED, DT_LEFT | DT_SINGLELINE);
    yy += 34;

    int rowH = 56, gap = 10;
    for (size_t i = 0; i < s->games.size(); ++i) {
        bool sel = (s->selectedGame == i);
        bool hover = (s->hoverRow == (int)i);
        RECT row{ r.left + PAD, yy, r.right - PAD, yy + rowH };
        if (sel || hover) {
            FillRect(mem, &row, sel ? s->gdi.brushCellGold : s->gdi.brushCellHover);
        } else {
            FillRect(mem, &row, s->gdi.brushCell);
        }
        HPEN p = (HPEN)SelectObject(mem, sel ? s->gdi.penGold : s->gdi.penBorder);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, row.left, row.top, row.right, row.bottom, 8, 8);
        SelectObject(mem, p);

        RECT glyph{ row.left + 12, row.top + (rowH - 40) / 2, row.left + 12 + 40, row.top + (rowH - 40) / 2 + 40 };
        DrawBoardGlyph(mem, glyph, *s->games[i], s->gdi);

        std::wstring name;
        ToWide(name, s->games[i]->name());
        RECT nr{ glyph.right + 14, row.top + 4, row.right - 90, row.top + 22 };
        DrawTextW2(mem, name, nr, sel ? s->fontBig : s->fontNormal, sel ? C_BACKGROUND : C_TEXT, DT_LEFT | DT_SINGLELINE);

        std::wstring badge;
        COLORREF badgeBg;
        SidebarBadge(i, badge, badgeBg);
        SIZE sz{}; HFONT of = (HFONT)SelectObject(mem, s->fontSmall);
        GetTextExtentPoint32W(mem, badge.c_str(), (int)badge.size(), &sz);
        SelectObject(mem, of);
        int bw = (int)sz.cx + 16, bh = 20;
        RECT br{ row.right - 12 - bw, row.top + (rowH - bh) / 2, row.right - 12, row.top + (rowH - bh) / 2 + bh };
        FillRounded(mem, br, badgeBg, 6);
        SetBkMode(mem, TRANSPARENT);
        SetTextColor(mem, C_BACKGROUND);
        HFONT bf = (HFONT)SelectObject(mem, s->fontSmall);
        DrawTextW(mem, badge.c_str(), (int)badge.size(), &br, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mem, bf);

        AddRegion(s, 1000 + (int)i, row);
        yy += rowH + gap;
    }
}

static void DrawPlayerBlock(AppState* s, HDC mem, int x, int y, const wchar_t* name, char sym, COLORREF pcolor, int type, int baseAction) {
    std::wstring scoreName = name;
    int score = s->curDesc ? ((sym == s->curDesc->symbols()[0]) ? s->p1Score : s->p2Score) : 0;
    scoreName += L" (" + std::to_wstring(score) + L")";
    DrawTextW2(mem, scoreName, { x, y, x + 200, y + 22 }, s->fontNormal, C_TEXT, DT_LEFT | DT_SINGLELINE);
    int chip = 20;
    RECT cr{ x + 210, y, x + 210 + chip, y + chip };
    FillRounded(mem, cr, pcolor, 4);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, C_BACKGROUND);
    HFONT f = (HFONT)SelectObject(mem, s->fontSmall);
    wchar_t ch[2] = { (wchar_t)sym, 0 };
    DrawTextW(mem, ch, 1, &cr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mem, f);

    const wchar_t* labels[3] = { L"Human", L"Random", L"Smart AI" };
    int bw = 66, gap = 6, py = y + 30;
    for (int i = 0; i < 3; ++i) {
        bool sel = (type == i);
        RECT b{ x + i * (bw + gap), py, x + i * (bw + gap) + bw, py + 26 };
        FillRect(mem, &b, sel ? s->gdi.brushCellGold : s->gdi.brushPanel);
        HPEN p = (HPEN)SelectObject(mem, sel ? s->gdi.penGold : s->gdi.penBorder);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, b.left, b.top, b.right, b.bottom, 6, 6);
        SelectObject(mem, p);
        SetBkMode(mem, TRANSPARENT);
        SetTextColor(mem, sel ? C_BACKGROUND : C_TEXT);
        HFONT of = (HFONT)SelectObject(mem, s->fontSmall);
        DrawTextW(mem, labels[i], (int)wcslen(labels[i]), &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mem, of);
        AddRegion(s, baseAction + i, b);
    }
}

static void DrawHeader(AppState* s, HDC mem, RECT r) {
    FillRectColor(mem, &r, C_PANEL);
    auto syms = s->curDesc ? s->curDesc->symbols() : std::array<char, 2>{'X', 'O'};
    int x = r.left + PAD;
    DrawPlayerBlock(s, mem, x, 16, L"Player 1", syms[0], C_PLAYER1, s->p1Type, ACT_TYPE_P1_HUMAN);
    DrawPlayerBlock(s, mem, x + 276, 16, L"Player 2", syms[1], C_PLAYER2, s->p2Type, ACT_TYPE_P2_HUMAN);

    int by = 46;
    int bx = x + 536;
    RECT ng{ bx, by, bx + 100, by + 34 };
    DrawButton(s, mem, ng, L"New Game", s->fontNormal, false);
    AddRegion(s, ACT_NEW_GAME, ng);
    RECT rst{ ng.right + 10, by, ng.right + 10 + 80, by + 34 };
    DrawButton(s, mem, rst, L"Reset", s->fontNormal, false);
    AddRegion(s, ACT_RESET, rst);
    RECT con{ rst.right + 10, by, rst.right + 10 + 92, by + 34 };
    DrawButton(s, mem, con, L"Continue", s->fontNormal, false);
    AddRegion(s, ACT_CONTINUE, con);

    std::wstring status;
    if (s->engine && s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        ToWide(status, s->engine->get_status_message());
    } else {
        status = L"Match Status: In Progress";
    }
    RECT sr{ r.right - 300, by + 6, r.right - PAD, by + 34 };
    DrawTextW2(mem, status, sr, s->fontNormal, C_MUTED, DT_RIGHT | DT_SINGLELINE);
}

static void DrawReferenceCard(AppState* s, HDC mem, RECT card, int index, const GameDescriptor& d, bool hover) {
    int lift = hover ? 4 : 0;
    RECT c{ card.left, card.top - lift, card.right, card.bottom - lift };
    RECT sh{ c.left + 3, c.top + 3, c.right + 3, c.bottom + 3 };
    FillRect(mem, &sh, s->gdi.brushCellShadow);
    FillRect(mem, &c, s->gdi.brushPanel);
    HPEN p = (HPEN)SelectObject(mem, hover ? s->gdi.penHover : s->gdi.penBorder);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, c.left, c.top, c.right, c.bottom, 10, 10);
    SelectObject(mem, p);

    int yy = c.top + 12;
    std::wstring label;
    ToWide(label, std::to_string(index + 1) + ". " + d.name());
    DrawTextW2(mem, label, { c.left + 14, yy, c.right - 14, yy + 26 }, s->fontBig, C_TEXT, DT_LEFT | DT_SINGLELINE);
    yy += 30;

    RECT glyph{ c.left + 14, yy, c.right - 14, yy + 80 };
    DrawBoardGlyph(mem, glyph, d, s->gdi);
    yy += 88;

    RECT cr{ c.left + 14, yy, c.right - 14, yy + 24 };
    DrawPlayerChips(mem, cr, d, s->gdi);
}

static void DrawReference(AppState* s, HDC mem, RECT r) {
    DrawTextW2(mem, L"Overview Reference Guide", { r.left + PAD, r.top + PAD, r.right - PAD, r.top + PAD + 30 }, s->fontBig, C_TEXT, DT_LEFT | DT_SINGLELINE);

    int yy = r.top + PAD + 46;
    int cols = 5;
    int availW = r.right - r.left - 2 * PAD;
    int gap = 14;
    int cardW = (availW - (cols - 1) * gap) / cols;
    int cardH = 190;
    int startX = r.left + PAD;
    for (size_t i = 0; i < s->games.size(); ++i) {
        int col = (int)i % cols, row = (int)i / cols;
        int x = startX + col * (cardW + gap);
        int y = yy + row * (cardH + gap);
        bool hover = (s->hoverCard == (int)i);
        RECT card{ x, y, x + cardW, y + cardH };
        DrawReferenceCard(s, mem, card, (int)i, *s->games[i], hover);
        AddRegion(s, 2000 + (int)i, card);
    }
}

static void DrawPlayerCard(AppState* s, HDC mem, const RECT& r, const std::wstring& name, char sym, const std::wstring& type, const std::wstring& extra, HFONT fN, HFONT fS) {
    FillRect(mem, &r, s->gdi.brushPanel);
    HPEN p = (HPEN)SelectObject(mem, s->gdi.penBorder);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, r.left, r.top, r.right, r.bottom, 8, 8);
    SelectObject(mem, p);
    COLORREF pc = (sym == 'X') ? C_PLAYER1 : C_PLAYER2;
    RECT symR{ r.left + 10, r.top + 8, r.left + 40, r.top + 34 };
    HFONT of = (HFONT)SelectObject(mem, fN);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, pc);
    wchar_t s2[2] = { (wchar_t)sym, 0 };
    DrawTextW(mem, s2, 1, &symR, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mem, of);
    RECT nR{ r.left + 44, r.top + 6, r.right - 10, r.top + 26 };
    DrawTextW2(mem, name, nR, fN, C_TEXT, DT_LEFT | DT_SINGLELINE);
    RECT tR{ r.left + 44, r.top + 26, r.right - 10, r.top + 44 };
    DrawTextW2(mem, type, tR, fS, C_MUTED, DT_LEFT | DT_SINGLELINE);
    if (!extra.empty()) {
        RECT eR{ r.left + 10, r.bottom - 22, r.right - 10, r.bottom - 4 };
        DrawTextW2(mem, extra, eR, fS, C_GOLD, DT_LEFT | DT_SINGLELINE);
    }
}

static void DrawPlay(AppState* s, HDC mem, RECT r) {
    int pad = PAD;
    int hudH = 96;
    int btnH = gui::BTN_H;

    // Status bar
    RECT status{ r.left + pad, r.top + pad, r.right - pad, r.top + pad + 30 };
    std::wstring st;
    COLORREF stCol = C_TEXT;
    if (s->statusRed && !s->statusText.empty()) {
        ToWide(st, s->statusText);
        stCol = C_PLAYER2;
    } else if (s->engine) {
        auto& cp = s->engine->get_current_player();
        st = L"Turn: " + S(cp.get_name()) + L" (" + std::wstring(1, cp.get_symbol()) + L")";
        stCol = (s->curDesc && cp.get_symbol() == s->curDesc->symbols()[0]) ? C_PLAYER1 : C_PLAYER2;
    }
    DrawTextW2(mem, st, status, s->fontBig, stCol, DT_LEFT | DT_SINGLELINE);

    // Player cards
    int cardW = (r.right - r.left - 2 * pad - 16) / 2;
    int cardY = status.bottom + 8;
    RECT c1{ r.left + pad, cardY, r.left + pad + cardW, cardY + hudH - 40 };
    RECT c2{ c1.right + 16, cardY, c1.right + 16 + cardW, cardY + hudH - 40 };
    if (s->engine && s->curDesc && s->players[0] && s->players[1]) {
        auto typeStr = [](bgf::PlayerType t) -> std::string {
            if (t == bgf::PlayerType::HUMAN) return "Human";
            if (t == bgf::PlayerType::RANDOM) return "Random";
            return "Smart AI";
        };
        std::wstring n1, ty1, ex1, n2, ty2, ex2;
        ToWide(n1, s->players[0]->get_name());
        ToWide(ty1, typeStr(s->players[0]->get_type()));
        ToWide(n2, s->players[1]->get_name());
        ToWide(ty2, typeStr(s->players[1]->get_type()));
        ToWide(ex1, s->curDesc->sideInfo(s->engine->get_board()));
        ToWide(ex2, s->curDesc->sideInfo(s->engine->get_board()));
        DrawPlayerCard(s, mem, c1, n1, s->players[0]->get_symbol(), ty1, ex1, s->fontNormal, s->fontSmall);
        DrawPlayerCard(s, mem, c2, n2, s->players[1]->get_symbol(), ty2, ex2, s->fontNormal, s->fontSmall);
    }

    // Board area (centered)
    int boardTop = cardY + hudH - 40 + 12;
    RECT boardArea{ r.left + pad, boardTop, r.right - pad, r.bottom - pad - btnH - 12 };
    int baW = boardArea.right - boardArea.left;
    int baH = boardArea.bottom - boardArea.top;
    int size = std::min(baW, baH);
    int bx = boardArea.left + (baW - size) / 2;
    int by = boardArea.top + (baH - size) / 2;
    s->boardView.setBounds(bx, by, size, size);
    s->boardView.paint(mem);

    // Buttons
    int by2 = r.bottom - pad - btnH;
    int btnW = 130;
    RECT restartB{ r.left + pad, by2, r.left + pad + btnW, by2 + btnH };
    DrawButton(s, mem, restartB, L"Restart", s->fontNormal, false);
    AddRegion(s, ACT_RESTART, restartB);
    RECT backB{ restartB.right + 12, by2, restartB.right + 12 + btnW, by2 + btnH };
    DrawButton(s, mem, backB, L"Back to Guide", s->fontNormal, false);
    AddRegion(s, ACT_BACK, backB);
    RECT rulesB{ backB.right + 12, by2, backB.right + 12 + btnW, by2 + btnH };
    DrawButton(s, mem, rulesB, L"Rules", s->fontNormal, false);
    AddRegion(s, ACT_RULES, rulesB);

    // Game-over banner
    if (s->engine && s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        RECT banner{ r.left + pad + 40, r.top + (r.bottom - r.top) / 2 - 40, r.right - pad - 40, r.top + (r.bottom - r.top) / 2 + 40 };
        FillRect(mem, &banner, s->gdi.brushPanel);
        HPEN bp = (HPEN)SelectObject(mem, s->gdi.penGold);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, banner.left, banner.top, banner.right, banner.bottom, 12, 12);
        SelectObject(mem, bp);
        std::wstring gm;
        ToWide(gm, s->engine->get_status_message());
        RECT gmR{ banner.left + 16, banner.top, banner.right - 16, banner.bottom };
        DrawTextW2(mem, gm, gmR, s->fontBig, C_GOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static void DrawSettings(AppState* s, HDC mem, RECT r) {
    int y = r.top + PAD;
    DrawTextW2(mem, L"Settings", { r.left + PAD, y, r.right - PAD, y + 30 }, s->fontBig, C_TEXT, DT_LEFT | DT_SINGLELINE);
    y += 46;
    RECT toggleR{ r.left + PAD, y, r.left + PAD + 260, y + gui::BTN_H };
    std::wstring lbl = s->reduceMotion ? L"Reduce motion: ON" : L"Reduce motion: OFF";
    DrawButton(s, mem, toggleR, lbl, s->fontNormal, false);
    AddRegion(s, ACT_TOGGLE_MOTION, toggleR);
    y += gui::BTN_H + 20;
    RECT backB{ r.left + PAD, y, r.left + PAD + 140, y + gui::BTN_H };
    DrawButton(s, mem, backB, L"Back", s->fontNormal, false);
    AddRegion(s, ACT_BACK, backB);
}

static void StartGame(HWND hwnd, size_t index);
static void SelectGame(HWND hwnd, size_t idx);

static void SelectGame(HWND hwnd, size_t idx) {
    StartGame(hwnd, idx);
}

static void StartGame(HWND hwnd, size_t index) {
    AppState* s = GetState(hwnd);
    if (!s || index >= s->games.size()) return;
    s->selectedGame = index;
    auto desc = s->games[index];
    s->curDesc = desc;
    auto syms = desc->symbols();
    auto board = desc->makeBoard();

    bgf::PlayerType t1 = ToPlayerType(s->p1Type);
    bgf::PlayerType t2 = ToPlayerType(s->p2Type);
    auto p1 = desc->makePlayer(s->p1Name, syms[0], t1);
    auto p2 = desc->makePlayer(s->p2Name, syms[1], t2);
    s->players[0] = p1;
    s->players[1] = p2;

    s->engine = std::make_unique<bgf::GameEngine<char>>( board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    s->gameOverShown = false;
    s->statusText = "";
    s->statusRed = false;

    RECT rc; GetClientRect(hwnd, &rc);
    int pad = PAD;
    int hudH = 96;
    int btnH = gui::BTN_H;
    RECT boardArea{ rc.left + pad, rc.top + HEADER_H + pad + 30 + 8 + hudH - 40 + 12, rc.right - pad, rc.bottom - pad - btnH - 12 };
    int baW = boardArea.right - boardArea.left;
    int baH = boardArea.bottom - boardArea.top;
    int size = std::min(baW, baH);
    int bx = boardArea.left + (baW - size) / 2;
    int by = boardArea.top + (baH - size) / 2;
    s->boardView.setBounds(bx, by, size, size);
    s->boardView.setDescriptor(*desc);
    s->boardView.setBoard(board->get_display_matrix());
    s->boardView.setReduceMotion(s->reduceMotion);
    s->boardView.setCurrentSymbol(s->engine->get_current_player().get_symbol());
    s->boardView.setAvailableNumbers(desc->availableNumbers(*board, s->engine->get_current_player().get_symbol()));
    s->boardView.setCallbacks(BoardViewCallbacks{
        [hwnd](int r, int c) {
            AppState* st = GetState(hwnd);
            if (!st || !st->engine) return;
            char sym = st->engine->get_current_player().get_symbol();
            if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
            auto before = st->engine->get_board().get_display_matrix();
            bgf::Move<char> move(r, c, sym);
            if (!st->engine->submit_move(move)) {
                st->statusText = "Invalid move.";
                st->boardView.startShake();
                st->statusRed = true;
            } else {
                auto after = st->engine->get_board().get_display_matrix();
                st->statusRed = false;
                st->statusText = "";
                if (st->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                    st->statusText = st->engine->get_status_message();
                    int cur = CurPlayerIndex(*st->engine, st->curDesc->symbols());
                    if (st->engine->get_status() == bgf::GameStatus::WIN) {
                        if (cur == 0) st->p1Score++; else st->p2Score++;
                    } else if (st->engine->get_status() == bgf::GameStatus::LOSE) {
                        int opp = 1 - cur;
                        if (opp == 0) st->p1Score++; else st->p2Score++;
                    }
                    if (!st->gameOverShown) {
                        st->gameOverShown = true;
                        std::string m = st->engine->get_status_message();
                        if (m.empty()) m = "Game over.";
                        MessageBoxA(hwnd, m.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                    }
                } else if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    SetTimer(hwnd, AI_TIMER_ID, 700, nullptr);
                }
                st->boardView.setBoard(after);
                st->boardView.setCurrentSymbol(st->engine->get_current_player().get_symbol());
                st->boardView.setAvailableNumbers(st->curDesc->availableNumbers(st->engine->get_board(), st->engine->get_current_player().get_symbol()));
                for (int rr = 0; rr < (int)before.size() && rr < (int)after.size(); ++rr) {
                    for (int cc = 0; cc < (int)before[rr].size() && cc < (int)after[rr].size(); ++cc) {
                        if (before[rr][cc] != after[rr][cc] && after[rr][cc] == sym) {
                            st->boardView.startDropAnim(cc, rr, sym);
                        }
                    }
                }
            }
            invalidateWhole(hwnd);
        },
        [hwnd](int col) {
            AppState* st = GetState(hwnd);
            if (!st || !st->engine) return;
            char sym = st->engine->get_current_player().get_symbol();
            if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
            auto before = st->engine->get_board().get_display_matrix();
            int rows = st->engine->get_board().get_rows();
            int landedRow = -1;
            bgf::Move<char> cmove(0, col, sym);
            if (!st->engine->submit_move(cmove)) {
                st->statusText = "Invalid move.";
                st->boardView.startShake();
                st->statusRed = true;
            } else {
                auto after = st->engine->get_board().get_display_matrix();
                st->statusRed = false;
                st->statusText = "";
                for (int rr = rows - 1; rr >= 0; --rr) {
                    if (rr < (int)before.size() && rr < (int)after.size() && col < (int)before[rr].size() && col < (int)after[rr].size() &&
                        before[rr][col] != after[rr][col] && after[rr][col] == sym) {
                        landedRow = rr;
                        break;
                    }
                }
                if (st->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                    st->statusText = st->engine->get_status_message();
                    int cur = CurPlayerIndex(*st->engine, st->curDesc->symbols());
                    if (st->engine->get_status() == bgf::GameStatus::WIN) {
                        if (cur == 0) st->p1Score++; else st->p2Score++;
                    } else if (st->engine->get_status() == bgf::GameStatus::LOSE) {
                        int opp = 1 - cur;
                        if (opp == 0) st->p1Score++; else st->p2Score++;
                    }
                    if (!st->gameOverShown) {
                        st->gameOverShown = true;
                        std::string m = st->engine->get_status_message();
                        if (m.empty()) m = "Game over.";
                        MessageBoxA(hwnd, m.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                    }
                } else if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    SetTimer(hwnd, AI_TIMER_ID, 700, nullptr);
                }
                st->boardView.setBoard(after);
                st->boardView.setCurrentSymbol(st->engine->get_current_player().get_symbol());
                st->boardView.setAvailableNumbers(st->curDesc->availableNumbers(st->engine->get_board(), st->engine->get_current_player().get_symbol()));
                if (landedRow >= 0) st->boardView.startDropAnim(col, landedRow, sym);
            }
            invalidateWhole(hwnd);
        },
        [hwnd](int fr, int fc, int tr, int tc) {
            AppState* st = GetState(hwnd);
            if (!st || !st->engine) return;
            char sym = st->engine->get_current_player().get_symbol();
            if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
            bgf::Move<char> smove(tr, tc, sym, fr, fc);
            if (!st->engine->submit_move(smove)) {
                st->statusText = "Invalid move.";
                st->boardView.startShake();
                st->statusRed = true;
            } else {
                st->statusRed = false;
                st->statusText = "";
                if (st->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                    st->statusText = st->engine->get_status_message();
                    int cur = CurPlayerIndex(*st->engine, st->curDesc->symbols());
                    if (st->engine->get_status() == bgf::GameStatus::WIN) {
                        if (cur == 0) st->p1Score++; else st->p2Score++;
                    } else if (st->engine->get_status() == bgf::GameStatus::LOSE) {
                        int opp = 1 - cur;
                        if (opp == 0) st->p1Score++; else st->p2Score++;
                    }
                    if (!st->gameOverShown) {
                        st->gameOverShown = true;
                        std::string m = st->engine->get_status_message();
                        if (m.empty()) m = "Game over.";
                        MessageBoxA(hwnd, m.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                    }
                } else if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    SetTimer(hwnd, AI_TIMER_ID, 700, nullptr);
                }
                st->boardView.setBoard(st->engine->get_board().get_display_matrix());
                st->boardView.setCurrentSymbol(st->engine->get_current_player().get_symbol());
                st->boardView.setAvailableNumbers(st->curDesc->availableNumbers(st->engine->get_board(), st->engine->get_current_player().get_symbol()));
            }
            invalidateWhole(hwnd);
        },
        [hwnd](int r, int c, char letter) {
            AppState* st = GetState(hwnd);
            if (!st || !st->engine) return;
            if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
            bgf::Move<char> wmove(r, c, letter);
            if (!st->engine->submit_move(wmove)) {
                st->statusText = "Invalid move.";
                st->boardView.startShake();
                st->statusRed = true;
            } else {
                st->statusRed = false;
                st->statusText = "";
                if (st->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                    st->statusText = st->engine->get_status_message();
                    int cur = CurPlayerIndex(*st->engine, st->curDesc->symbols());
                    if (st->engine->get_status() == bgf::GameStatus::WIN) {
                        if (cur == 0) st->p1Score++; else st->p2Score++;
                    } else if (st->engine->get_status() == bgf::GameStatus::LOSE) {
                        int opp = 1 - cur;
                        if (opp == 0) st->p1Score++; else st->p2Score++;
                    }
                    if (!st->gameOverShown) {
                        st->gameOverShown = true;
                        std::string m = st->engine->get_status_message();
                        if (m.empty()) m = "Game over.";
                        MessageBoxA(hwnd, m.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                    }
                } else if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    SetTimer(hwnd, AI_TIMER_ID, 700, nullptr);
                }
                st->boardView.setBoard(st->engine->get_board().get_display_matrix());
                st->boardView.setCurrentSymbol(st->engine->get_current_player().get_symbol());
                st->boardView.setAvailableNumbers(st->curDesc->availableNumbers(st->engine->get_board(), st->engine->get_current_player().get_symbol()));
            }
            invalidateWhole(hwnd);
        },
        [hwnd](int r, int c, int number) {
            AppState* st = GetState(hwnd);
            if (!st || !st->engine) return;
            char sym = st->engine->get_current_player().get_symbol();
            if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
            bgf::Move<char> nmove(r, c, (char)(48 + number));
            if (!st->engine->submit_move(nmove)) {
                st->statusText = "Invalid move.";
                st->boardView.startShake();
                st->statusRed = true;
            } else {
                st->statusRed = false;
                st->statusText = "";
                if (st->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                    st->statusText = st->engine->get_status_message();
                    int cur = CurPlayerIndex(*st->engine, st->curDesc->symbols());
                    if (st->engine->get_status() == bgf::GameStatus::WIN) {
                        if (cur == 0) st->p1Score++; else st->p2Score++;
                    } else if (st->engine->get_status() == bgf::GameStatus::LOSE) {
                        int opp = 1 - cur;
                        if (opp == 0) st->p1Score++; else st->p2Score++;
                    }
                    if (!st->gameOverShown) {
                        st->gameOverShown = true;
                        std::string m = st->engine->get_status_message();
                        if (m.empty()) m = "Game over.";
                        MessageBoxA(hwnd, m.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                    }
                } else if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    SetTimer(hwnd, AI_TIMER_ID, 700, nullptr);
                }
                st->boardView.setBoard(st->engine->get_board().get_display_matrix());
                st->boardView.setCurrentSymbol(st->engine->get_current_player().get_symbol());
                st->boardView.setAvailableNumbers(st->curDesc->availableNumbers(st->engine->get_board(), st->engine->get_current_player().get_symbol()));
            }
            invalidateWhole(hwnd);
        },
        [hwnd](int r, int c) -> std::vector<std::pair<int,int>> {
            AppState* st = GetState(hwnd);
            if (!st || !st->engine) return {};
            auto vm = st->engine->get_board().get_valid_moves(st->engine->get_current_player().get_symbol());
            std::vector<std::pair<int,int>> out;
            for (auto& m : vm) {
                if (m.has_origin() && m.get_origin()->first == r && m.get_origin()->second == c) {
                    out.push_back({m.get_x(), m.get_y()});
                }
            }
            return out;
        }
    });
    s->screen = Screen::Play;
    // Auto-play: if opening player is AI/Random, start the AI timer.
    if (s->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
        SetTimer(hwnd, AI_TIMER_ID, 700, nullptr);
    }
    invalidateWhole(hwnd);
}

static void OnAiTimer(HWND hwnd) {
    AppState* s = GetState(hwnd);
    if (!s || !s->engine) return;
    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        KillTimer(hwnd, AI_TIMER_ID);
        s->aiThinking = false; s->aiReady = false;
        invalidateWhole(hwnd);
        return;
    }
    auto& cur = s->engine->get_current_player();

    if (s->aiThinking) {
        if (s->aiReady.load(std::memory_order_acquire)) {
            KillTimer(hwnd, AI_TIMER_ID);
            s->aiThinking = false;
            if (s->aiThread.joinable()) s->aiThread.join();
            if (s->aiPendingMove) {
                bool ok = s->engine->submit_move(*s->aiPendingMove);
                s->aiPendingMove.reset();
                if (ok) {
                    s->boardView.setBoard(s->engine->get_board().get_display_matrix());
                    s->boardView.setCurrentSymbol(s->engine->get_current_player().get_symbol());
                    s->boardView.setAvailableNumbers(s->curDesc->availableNumbers(s->engine->get_board(), s->engine->get_current_player().get_symbol()));
                    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                        s->statusText = s->engine->get_status_message();
                        int curTurn = CurPlayerIndex(*s->engine, s->curDesc->symbols());
                        if (s->engine->get_status() == bgf::GameStatus::WIN) {
                            if (curTurn == 0) s->p1Score++; else s->p2Score++;
                        } else if (s->engine->get_status() == bgf::GameStatus::LOSE) {
                            int opp = 1 - curTurn;
                            if (opp == 0) s->p1Score++; else s->p2Score++;
                        }
                        if (!s->gameOverShown) {
                            s->gameOverShown = true;
                            std::string msg = s->engine->get_status_message();
                            if (msg.empty()) msg = "Game over.";
                            MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                        }
                    } else {
                        SetTimer(hwnd, AI_TIMER_ID, 40, nullptr);
                    }
                } else {
                    KillTimer(hwnd, AI_TIMER_ID);
                }
            } else {
                // Smart AI failed to produce a move — fall back to Random AI so the game never stalls.
                bool ok = s->engine->step_ai();
                if (ok) {
                    s->boardView.setBoard(s->engine->get_board().get_display_matrix());
                    s->boardView.setCurrentSymbol(s->engine->get_current_player().get_symbol());
                    s->boardView.setAvailableNumbers(s->curDesc->availableNumbers(s->engine->get_board(), s->engine->get_current_player().get_symbol()));
                    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                        s->statusText = s->engine->get_status_message();
                        int curTurn = CurPlayerIndex(*s->engine, s->curDesc->symbols());
                        if (s->engine->get_status() == bgf::GameStatus::WIN) {
                            if (curTurn == 0) s->p1Score++; else s->p2Score++;
                        } else if (s->engine->get_status() == bgf::GameStatus::LOSE) {
                            int opp = 1 - curTurn;
                            if (opp == 0) s->p1Score++; else s->p2Score++;
                        }
                        if (!s->gameOverShown) {
                            s->gameOverShown = true;
                            std::string msg = s->engine->get_status_message();
                            if (msg.empty()) msg = "Game over.";
                            MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                        }
                    } else {
                        SetTimer(hwnd, AI_TIMER_ID, 40, nullptr);
                    }
                } else {
                    KillTimer(hwnd, AI_TIMER_ID);
                }
            }
        } else {
            invalidateWhole(hwnd);
        }
        invalidateWhole(hwnd);   // FIX: repaint after the Smart AI's move was applied
        return;
    }

    if (cur.get_type() == bgf::PlayerType::HUMAN) {
        KillTimer(hwnd, AI_TIMER_ID);
        s->aiThinking = false; s->aiReady = false;
        return;
    }
    if (cur.get_type() == bgf::PlayerType::RANDOM) {
        KillTimer(hwnd, AI_TIMER_ID);
        s->aiThinking = false; s->aiReady = false;
        bool ok = s->engine->step_ai();
        if (ok) {
            s->boardView.setBoard(s->engine->get_board().get_display_matrix());
            s->boardView.setCurrentSymbol(s->engine->get_current_player().get_symbol());
            s->boardView.setAvailableNumbers(s->curDesc->availableNumbers(s->engine->get_board(), s->engine->get_current_player().get_symbol()));
            if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                s->statusText = s->engine->get_status_message();
                int curTurn = CurPlayerIndex(*s->engine, s->curDesc->symbols());
                if (s->engine->get_status() == bgf::GameStatus::WIN) {
                    if (curTurn == 0) s->p1Score++; else s->p2Score++;
                } else if (s->engine->get_status() == bgf::GameStatus::LOSE) {
                    int opp = 1 - curTurn;
                    if (opp == 0) s->p1Score++; else s->p2Score++;
                }
                if (!s->gameOverShown) {
                    s->gameOverShown = true;
                    std::string msg = s->engine->get_status_message();
                    if (msg.empty()) msg = "Game over.";
                    MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                }
            } else {
                SetTimer(hwnd, AI_TIMER_ID, 40, nullptr);
            }
        } else {
            KillTimer(hwnd, AI_TIMER_ID);
        }
        invalidateWhole(hwnd);
        return;
    }

    // Smart AI: minimax runs in a background thread on a board clone.
    s->aiThinking = true;
    s->aiReady = false;
    auto sim = s->engine->get_board().clone();
    auto aiPlayer = s->players[CurPlayerIndex(*s->engine, s->curDesc->symbols())];
    aiPlayer->set_board_ptr(sim.get());
    s->aiThread = std::thread([sim = std::move(sim), aiPlayer, s]() mutable {
        std::optional<bgf::Move<char>> m;
        try {
            m = aiPlayer->choose_move();
        } catch (...) {
            m = std::nullopt;
        }
        s->aiPendingMove = m;
        aiPlayer->set_board_ptr(&s->engine->get_board());
        s->aiReady.store(true, std::memory_order_release);
    });
    SetTimer(hwnd, AI_TIMER_ID, 40, nullptr);   // FIX: poll for the result every 40 ms (was 700 ms)
    invalidateWhole(hwnd);
}

static void HandleAction(HWND hwnd, int action) {
    AppState* s = GetState(hwnd);
    if (!s) return;
    switch (action) {
    case ACT_RESTART:
        StartGame(hwnd, s->selectedGame);
        break;
    case ACT_BACK:
        s->screen = Screen::Reference;
        invalidateWhole(hwnd);
        break;
    case ACT_SETTINGS:
        s->screen = Screen::Settings;
        invalidateWhole(hwnd);
        break;
    case ACT_NEW_GAME:
        s->p1Score = 0;
        s->p2Score = 0;
        StartGame(hwnd, s->selectedGame);
        break;
    case ACT_RESET:
        s->p1Score = 0;
        s->p2Score = 0;
        StartGame(hwnd, s->selectedGame);
        break;
    case ACT_CONTINUE:
        StartGame(hwnd, s->selectedGame);
        break;
    case ACT_RULES:
        if (s->curDesc) {
            std::string r = s->curDesc->rulesText();
            std::wstring w;
            ToWide(w, r);
            MessageBoxW(hwnd, w.c_str(), L"Rules", MB_OK | MB_ICONINFORMATION);
        }
        break;
    case ACT_TOGGLE_MOTION:
        s->reduceMotion = !s->reduceMotion;
        if (s->engine) s->boardView.setReduceMotion(s->reduceMotion);
        invalidateWhole(hwnd);
        break;
    case ACT_TYPE_P1_HUMAN: s->p1Type = 0; invalidateWhole(hwnd); break;
    case ACT_TYPE_P1_RANDOM: s->p1Type = 1; invalidateWhole(hwnd); break;
    case ACT_TYPE_P1_AI: s->p1Type = 2; invalidateWhole(hwnd); break;
    case ACT_TYPE_P2_HUMAN: s->p2Type = 0; invalidateWhole(hwnd); break;
    case ACT_TYPE_P2_RANDOM: s->p2Type = 1; invalidateWhole(hwnd); break;
    case ACT_TYPE_P2_AI: s->p2Type = 2; invalidateWhole(hwnd); break;
    default:
        if (action >= 1000 && action < 2000) SelectGame(hwnd, action - 1000);
        else if (action >= 2000 && action < 3000) SelectGame(hwnd, action - 2000);
        break;
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        AppState* s = reinterpret_cast<AppState*>(((LPCREATESTRUCTA)lParam)->lpCreateParams);
        s->hinst = ((LPCREATESTRUCTA)lParam)->hInstance;
        s->hwnd = hwnd;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)s);
        BuildGameList(s);
        CreateFonts(s);
        InitCommonControls();
        s->screen = Screen::Reference;
        SetTimer(hwnd, TICK_TIMER_ID, 16, nullptr);
        return 0;
    }
    case WM_TIMER:
        if (wParam == AI_TIMER_ID) OnAiTimer(hwnd);
        else if (wParam == TICK_TIMER_ID) {
            AppState* s = GetState(hwnd);
            if (s && s->boardView.animating()) {
                if (s->boardView.tick()) invalidateWhole(hwnd);
            } else {
                KillTimer(hwnd, TICK_TIMER_ID);
            }
        }
        return 0;
    case WM_LBUTTONDOWN: {
        AppState* s = GetState(hwnd);
        if (!s) break;
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        for (auto& reg : s->regions) {
            if (x >= reg.rect.left && x < reg.rect.right && y >= reg.rect.top && y < reg.rect.bottom) {
                HandleAction(hwnd, reg.action);
                return 0;
            }
        }
        if (s->screen == Screen::Play && s->engine) {
            if (s->boardView.onLButtonDown(x, y)) return 0;
        }
        break;
    }
    case WM_MOUSEMOVE: {
        AppState* s = GetState(hwnd);
        if (!s) break;
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        int newHoverRow = -1;
        for (auto& reg : s->regions) {
            if (reg.action >= 1000 && reg.action < 2000 &&
                x >= reg.rect.left && x < reg.rect.right && y >= reg.rect.top && y < reg.rect.bottom) {
                newHoverRow = reg.action - 1000;
                break;
            }
        }
        if (newHoverRow != s->hoverRow) { s->hoverRow = newHoverRow; invalidateWhole(hwnd); }
        if (s->screen == Screen::Reference) {
            int newHoverCard = -1;
            for (auto& reg : s->regions) {
                if (reg.action >= 2000 && reg.action < 3000 &&
                    x >= reg.rect.left && x < reg.rect.right && y >= reg.rect.top && y < reg.rect.bottom) {
                    newHoverCard = reg.action - 2000;
                    break;
                }
            }
            if (newHoverCard != s->hoverCard) { s->hoverCard = newHoverCard; invalidateWhole(hwnd); }
        } else if (s->screen == Screen::Play && s->engine) {
            s->boardView.onMouseMove(x, y);
        }
        break;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int cx = rc.right - rc.left, cy = rc.bottom - rc.top;
        AppState* s = GetState(hwnd);
        if (!s || cx <= 0 || cy <= 0 || !hdc) { EndPaint(hwnd, &ps); return 0; }

        // Defensive: ensure GDI brushes exist
        if (!s->gdi.brushBackground) {
            // CreateFonts may not have run yet; fall back to stock brush
            FillRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        } else {
            FillRect(hdc, &rc, s->gdi.brushBackground);
        }

        RECT sidebar{ 0, 0, SIDEBAR_W, cy };
        DrawSidebar(s, hdc, sidebar);
        RECT header{ SIDEBAR_W, 0, rc.right, HEADER_H };
        DrawHeader(s, hdc, header);
        RECT mainView{ SIDEBAR_W, HEADER_H, rc.right, rc.bottom };
        switch (s->screen) {
        case Screen::Reference: DrawReference(s, hdc, mainView); break;
        case Screen::Play: DrawPlay(s, hdc, mainView); break;
        case Screen::Settings: DrawSettings(s, hdc, mainView); break;
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY: {
        KillTimer(hwnd, AI_TIMER_ID);
        KillTimer(hwnd, TICK_TIMER_ID);
        AppState* s = GetState(hwnd);
        if (s) {
            if (s->aiThread.joinable()) s->aiThread.join();
            if (s->bb.dc) BackBuffer::release(s->bb);
            DestroyFonts(s);
        }
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    (void)nCmdShow;
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "FCAIGameWindow";
    if (!RegisterClassExA(&wc)) return 1;

    AppState* s = new AppState();
    s->hinst = hInstance;
    HWND hwnd = CreateWindowExA(
        0, "FCAIGameWindow", "FCAI Board Game Suite",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1300, 850,
        nullptr, nullptr, hInstance, s);
    if (!hwnd) { delete s; return 1; }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    BackBuffer::release(s->bb);
    delete s;
    return static_cast<int>(msg.wParam);
}
