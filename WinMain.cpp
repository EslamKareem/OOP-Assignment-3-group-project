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

enum class Screen { Home, Setup, Play, Settings };

constexpr UINT_PTR AI_TIMER_ID = 1;
constexpr UINT_PTR TICK_TIMER_ID = 2;

enum ActionId {
    ACT_RESTART = 2000,
    ACT_BACK = 2001,
    ACT_SETTINGS = 2002,
    ACT_START = 2003,
    ACT_TOGGLE_MOTION = 2004,
    ACT_RULES = 2005,
    ACT_TYPE_P1_HUMAN = 2100,
    ACT_TYPE_P1_RANDOM = 2101,
    ACT_TYPE_P1_AI = 2102,
    ACT_TYPE_P2_HUMAN = 2110,
    ACT_TYPE_P2_RANDOM = 2111,
    ACT_TYPE_P2_AI = 2112,
    ACT_FOCUS_P1_NAME = 2200,
    ACT_FOCUS_P2_NAME = 2201
};

struct TextField {
    std::string text;
    bool focused = false;
    RECT bounds{};
};

struct ClickRegion {
    int action;
    RECT rect;
};

// Cached back buffer for double-buffered painting (created once, resized as needed)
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
    Screen screen = Screen::Home;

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

    TextField p1Field, p2Field;
    int setupP1Type = 0;
    int setupP2Type = 0;

    int hoverCard = -1;
    std::vector<ClickRegion> regions;

    std::string statusText;
    bool statusRed = false;
    bool gameOverShown = false;

    bool reduceMotion = false;
    int aiTurnIndex = 0;
    bool aiThinking = false;
    std::atomic<bool> aiReady{false};
    std::optional<bgf::Move<char>> aiPendingMove;
    std::thread aiThread;

    // Debug counter for paint ms
    bool showPaintMs = false;
    double lastPaintMs = 0.0;

    // Dirty rect for partial invalidation
    RECT dirtyRect{};
    bool dirtyPending = false;
};

static AppState* GetState(HWND hwnd) {
    return reinterpret_cast<AppState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
}

static void invalidateRect(HWND hwnd, const RECT* r) {
    AppState* s = GetState(hwnd);
    if (!s) return;
    if (!r) {
        s->dirtyPending = true;
        return;
    }
    if (!s->dirtyPending) {
        s->dirtyRect = *r;
        s->dirtyPending = true;
    } else {
        s->dirtyRect.left = std::min(s->dirtyRect.left, r->left);
        s->dirtyRect.top  = std::min(s->dirtyRect.top,  r->top);
        s->dirtyRect.right = std::max(s->dirtyRect.right, r->right);
        s->dirtyRect.bottom = std::max(s->dirtyRect.bottom, r->bottom);
    }
    InvalidateRect(hwnd, r, FALSE);
}

static void invalidateWhole(HWND hwnd) {
    AppState* s = GetState(hwnd);
    if (s) { s->dirtyPending = true; }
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

static bgf::PlayerType ToPlayerType(int t) {
    if (t == 0) return bgf::PlayerType::HUMAN;
    if (t == 1) return bgf::PlayerType::RANDOM;
    return bgf::PlayerType::AI;
}

static void CreateFonts(AppState* s) {
    s->fontTitle = CreateFontW(-gui::FONT_TITLE, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, gui::FONT_FACE);
    s->fontBig = CreateFontW(-gui::FONT_BIG, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, gui::FONT_FACE);
    s->fontNormal = CreateFontW(-gui::FONT_NORMAL, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, gui::FONT_FACE);
    s->fontSmall = CreateFontW(-gui::FONT_SMALL, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, gui::FONT_FACE);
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
    int n = MultiByteToWideChar(CP_UTF8, 0, a.c_str(), (int)a.size(), nullptr, 0);
    w.resize(n);
    MultiByteToWideChar(CP_UTF8, 0, a.c_str(), (int)a.size(), &w[0], n);
}

static void DrawButton(AppState* s, HDC mem, const RECT& r, const std::wstring& label, HFONT f, bool hover) {
    FillRect(mem, &r, hover ? s->gdi.brushCellHover : s->gdi.brushPanel);
    HPEN p = (HPEN)SelectObject(mem, hover ? s->gdi.penHover : s->gdi.penBorder);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, r.left, r.top, r.right, r.bottom, 8, 8);
    SelectObject(mem, p);
    HFONT of = (HFONT)SelectObject(mem, f);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, gui::C_TEXT);
    RECT rCopy = r;
    DrawTextW(mem, label.c_str(), (int)label.size(), &rCopy, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mem, of);
}

static void DrawMiniGlyph(AppState* s, HDC mem, RECT r, const GameDescriptor& d) {
    int cols = d.columns(), rows = d.rows();
    int cell = std::min((r.right - r.left) / std::max(cols,1), (r.bottom - r.top) / std::max(rows,1));
    if (cell < 2) cell = 2;
    int gw = cell * cols, gh = cell * rows;
    int ox = r.left + ((r.right - r.left) - gw) / 2;
    int oy = r.top + ((r.bottom - r.top) - gh) / 2;
    auto cells = d.playableCells();
    for (int rr = 0; rr < rows; ++rr) {
        for (int cc = 0; cc < cols; ++cc) {
            RECT cellRect{ ox + cc*cell, oy + rr*cell, ox + cc*cell + cell, oy + rr*cell + cell };
            bool playable = cells.empty();
            for (auto& p : cells) if (p.first==rr && p.second==cc) playable = true;
            FillRect(mem, &cellRect, playable ? s->gdi.brushCell : s->gdi.brushInvalid);
            HPEN cp = (HPEN)SelectObject(mem, s->gdi.penCellBorder);
            SelectObject(mem, GetStockObject(NULL_BRUSH));
            Rectangle(mem, cellRect.left, cellRect.top, cellRect.right, cellRect.bottom);
            SelectObject(mem, cp);
        }
    }
}

static void DrawHome(AppState* s, HDC mem, const RECT& win) {
    s->regions.clear();
    s->hoverCard = -1;
    RECT title{ win.left + gui::PANEL_PAD, win.top + gui::PANEL_PAD,
                win.right - gui::PANEL_PAD, win.top + gui::PANEL_PAD + 40 };
    std::wstring t;
    ToWide(t, "FCAI Board Games");
    DrawTextW2(mem, t, title, s->fontTitle, gui::C_TEXT, DT_LEFT | DT_SINGLELINE);
    RECT tag{ title.left, title.bottom, title.right, title.bottom + 24 };
    std::wstring tg;
    ToWide(tg, "Eleven premium dark tabletop games");
    DrawTextW2(mem, tg, tag, s->fontNormal, gui::C_MUTED, DT_LEFT | DT_SINGLELINE);

    int cols = 4;
    int gridTop = tag.bottom + 20;
    int availW = (win.right - gui::PANEL_PAD) - (win.left + gui::PANEL_PAD);
    int cardW = (availW - (cols - 1) * 16) / cols;
    int cardH = 150;
    int startX = win.left + gui::PANEL_PAD;

    for (size_t i = 0; i < s->games.size(); ++i) {
        int col = (int)i % cols;
        int row = (int)i / cols;
        int x = startX + col * (cardW + 16);
        int y = gridTop + row * (cardH + 16);
        bool hover = (s->hoverCard == (int)i);
        int lift = hover ? 4 : 0;
        RECT card{ x, y - lift, x + cardW, y + cardH - lift };
        // shadow
        RECT sh{ card.left + 3, card.top + 3, card.right + 3, card.bottom + 3 };
        FillRect(mem, &sh, s->gdi.brushCellShadow);
        FillRect(mem, &card, s->gdi.brushPanel);
        HPEN p = (HPEN)SelectObject(mem, hover ? s->gdi.penHover : s->gdi.penBorder);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, card.left, card.top, card.right, card.bottom, 10, 10);
        SelectObject(mem, p);

        RECT glyph{ card.left + 14, card.top + 14, card.left + 14 + 56, card.top + 14 + 56 };
        DrawMiniGlyph(s, mem, glyph, *s->games[i]);

        std::wstring name;
        ToWide(name, s->games[i]->name());
        RECT nameR{ glyph.right + 12, glyph.top, card.right - 12, glyph.top + 24 };
        DrawTextW2(mem, name, nameR, s->fontBig, gui::C_TEXT, DT_LEFT | DT_SINGLELINE);

        std::wstring tag2;
        ToWide(tag2, s->games[i]->tagline());
        RECT tagR{ glyph.right + 12, glyph.bottom + 4, card.right - 12, glyph.bottom + 26 };
        DrawTextW2(mem, tag2, tagR, s->fontSmall, gui::C_MUTED, DT_LEFT | DT_SINGLELINE);

        AddRegion(s, 1000 + (int)i, card);
    }
}

static void DrawTextField(AppState* s, HDC mem, const TextField& f, HFONT font) {
    FillRect(mem, &f.bounds, s->gdi.brushCell);
    HPEN p = (HPEN)SelectObject(mem, f.focused ? s->gdi.penHover : s->gdi.penBorder);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, f.bounds.left, f.bounds.top, f.bounds.right, f.bounds.bottom, 6, 6);
    SelectObject(mem, p);
    std::wstring w;
    ToWide(w, f.text);
    RECT t{ f.bounds.left + 10, f.bounds.top, f.bounds.right - 10, f.bounds.bottom };
    DrawTextW2(mem, w, t, font, gui::C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    if (f.focused) {
        SIZE sz{};
        HFONT of = (HFONT)SelectObject(mem, font);
        GetTextExtentPoint32W(mem, w.c_str(), (int)w.size(), &sz);
        SelectObject(mem, of);
        int cx = f.bounds.left + 10 + sz.cx + 2;
        HPEN caret = CreatePen(PS_SOLID, 2, gui::C_TEXT);
        HPEN ocp = (HPEN)SelectObject(mem, caret);
        MoveToEx(mem, cx, f.bounds.top + 8, nullptr);
        LineTo(mem, cx, f.bounds.bottom - 8);
        SelectObject(mem, ocp);
        DeleteObject(caret);
    }
}

static void DrawTypeToggle(HDC mem, const RECT& r, int selected, HFONT font, AppState* s, int baseAction) {
    const wchar_t* labels[3] = { L"Human", L"Random", L"Smart AI" };
    int n = 3;
    int bw = (r.right - r.left - (n - 1) * 6) / n;
    for (int i = 0; i < n; ++i) {
        RECT b{ r.left + i * (bw + 6), r.top, r.left + i * (bw + 6) + bw, r.bottom };
        bool sel = (selected == i);
        FillRect(mem, &b, sel ? s->gdi.brushCellGold : s->gdi.brushPanel);
        HPEN p = (HPEN)SelectObject(mem, sel ? s->gdi.penGold : s->gdi.penBorder);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, b.left, b.top, b.right, b.bottom, 6, 6);
        SelectObject(mem, p);
        HFONT of = (HFONT)SelectObject(mem, font);
        SetBkMode(mem, TRANSPARENT);
        SetTextColor(mem, sel ? gui::C_BACKGROUND : gui::C_TEXT);
        DrawTextW(mem, labels[i], (int)wcslen(labels[i]), &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mem, of);
        AddRegion(s, baseAction + i, b);
    }
}

static void DrawSetup(AppState* s, HDC mem, const RECT& win) {
    s->regions.clear();
    int pad = gui::PANEL_PAD;
    int y = win.top + pad;

    if (s->curDesc) {
        std::wstring name;
        ToWide(name, s->curDesc->name());
        RECT titleR{ win.left + pad, y, win.right - pad, y + 36 };
        DrawTextW2(mem, name, titleR, s->fontTitle, gui::C_TEXT, DT_LEFT | DT_SINGLELINE);
        y += 44;
        std::wstring rules;
        ToWide(rules, s->curDesc->rulesText());
        RECT rulesR{ win.left + pad, y, win.right - pad, y + 44 };
        DrawTextW2(mem, rules, rulesR, s->fontNormal, gui::C_MUTED, DT_LEFT | DT_WORDBREAK);
        y += 56;
    }

    int fieldH = 34;
    int labelW = 90;
    int toggleW = 240;
    int rowGap = 16;

    // Player 1
    RECT lbl1{ win.left + pad, y + 6, win.left + pad + labelW, y + 6 + 22 };
    std::wstring l1;
    ToWide(l1, "Player 1");
    DrawTextW2(mem, l1, lbl1, s->fontNormal, gui::C_TEXT, DT_LEFT | DT_SINGLELINE);
    s->p1Field.bounds = { win.left + pad + labelW, y, win.left + pad + labelW + 220, y + fieldH };
    DrawTextField(s, mem, s->p1Field, s->fontNormal);
    AddRegion(s, ACT_FOCUS_P1_NAME, s->p1Field.bounds);
    RECT t1{ s->p1Field.bounds.right + 16, y, s->p1Field.bounds.right + 16 + toggleW, y + fieldH };
    DrawTypeToggle(mem, t1, s->setupP1Type, s->fontSmall, s, ACT_TYPE_P1_HUMAN);
    y += fieldH + rowGap;

    // Player 2
    RECT lbl2{ win.left + pad, y + 6, win.left + pad + labelW, y + 6 + 22 };
    std::wstring l2;
    ToWide(l2, "Player 2");
    DrawTextW2(mem, l2, lbl2, s->fontNormal, gui::C_TEXT, DT_LEFT | DT_SINGLELINE);
    s->p2Field.bounds = { win.left + pad + labelW, y, win.left + pad + labelW + 220, y + fieldH };
    DrawTextField(s, mem, s->p2Field, s->fontNormal);
    AddRegion(s, ACT_FOCUS_P2_NAME, s->p2Field.bounds);
    RECT t2{ s->p2Field.bounds.right + 16, y, s->p2Field.bounds.right + 16 + toggleW, y + fieldH };
    DrawTypeToggle(mem, t2, s->setupP2Type, s->fontSmall, s, ACT_TYPE_P2_HUMAN);
    y += fieldH + rowGap + 20;

    // Buttons
    int btnW = 140;
    RECT startB{ win.left + pad, y, win.left + pad + btnW, y + gui::BTN_H };
    std::wstring startL;
    ToWide(startL, "Start");
    DrawButton(s, mem, startB, startL, s->fontNormal, false);
    AddRegion(s, ACT_START, startB);
    RECT backB{ startB.right + 16, y, startB.right + 16 + btnW, y + gui::BTN_H };
    std::wstring backL;
    ToWide(backL, "Back");
    DrawButton(s, mem, backB, backL, s->fontNormal, false);
    AddRegion(s, ACT_BACK, backB);
}

static void DrawPlayerCard(AppState* s, HDC mem, const RECT& r, const std::wstring& name, char sym, const std::wstring& type, const std::wstring& extra, HFONT fN, HFONT fS) {
    FillRect(mem, &r, s->gdi.brushPanel);
    HPEN p = (HPEN)SelectObject(mem, s->gdi.penBorder);
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, r.left, r.top, r.right, r.bottom, 8, 8);
    SelectObject(mem, p);
    COLORREF pc = (sym == 'X') ? gui::C_PLAYER1 : gui::C_PLAYER2;
    RECT symR{ r.left + 10, r.top + 8, r.left + 40, r.top + 38 };
    HFONT of = (HFONT)SelectObject(mem, fN);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, pc);
    wchar_t s2[2] = { (wchar_t)sym, 0 };
    DrawTextW(mem, s2, 1, &symR, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mem, of);
    RECT nR{ r.left + 44, r.top + 6, r.right - 10, r.top + 28 };
    DrawTextW2(mem, name, nR, fN, gui::C_TEXT, DT_LEFT | DT_SINGLELINE);
    RECT tR{ r.left + 44, r.top + 28, r.right - 10, r.top + 46 };
    DrawTextW2(mem, type, tR, fS, gui::C_MUTED, DT_LEFT | DT_SINGLELINE);
    if (!extra.empty()) {
        RECT eR{ r.left + 10, r.bottom - 24, r.right - 10, r.bottom - 4 };
        DrawTextW2(mem, extra, eR, fS, gui::C_GOLD, DT_LEFT | DT_SINGLELINE);
    }
}

static void DrawPlay(AppState* s, HDC mem, const RECT& win) {
    s->regions.clear();
    int pad = gui::PANEL_PAD;
    int hudH = 96;
    int btnH = gui::BTN_H;

    // Status bar
    RECT status{ win.left + pad, win.top + pad, win.right - pad, win.top + pad + 30 };
    std::wstring st;
    if (s->statusRed) {
        ToWide(st, s->statusText);
    } else if (!s->statusText.empty()) {
        ToWide(st, s->statusText);
    } else if (s->engine) {
        ToWide(st, "Turn: " + s->engine->get_current_player().get_name() + " (" + std::string(1, s->engine->get_current_player().get_symbol()) + ")");
    }
    DrawTextW2(mem, st, status, s->fontBig, s->statusRed ? gui::C_PLAYER2 : gui::C_TEXT, DT_LEFT | DT_SINGLELINE);

    // Player cards
    int cardW = (win.right - win.left - 2 * pad - 16) / 2;
    int cardY = status.bottom + 8;
    RECT c1{ win.left + pad, cardY, win.left + pad + cardW, cardY + hudH - 40 };
    RECT c2{ c1.right + 16, cardY, c1.right + 16 + cardW, cardY + hudH - 40 };
    if (s->engine && s->players[0] && s->players[1]) {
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

    // Board area
    RECT boardArea{ win.left + pad, cardY + hudH - 40 + 12, win.right - pad, win.bottom - pad - btnH - 12 };
    s->boardView.setBounds(boardArea.left, boardArea.top, boardArea.right - boardArea.left, boardArea.bottom - boardArea.top);
    s->boardView.paint(mem);

    // Buttons
    int btnW = 130;
    int by = win.bottom - pad - btnH;
    RECT restartB{ win.left + pad, by, win.left + pad + btnW, by + btnH };
    std::wstring rl;
    ToWide(rl, "Restart");
    DrawButton(s, mem, restartB, rl, s->fontNormal, false);
    AddRegion(s, ACT_RESTART, restartB);
    RECT backB{ restartB.right + 12, by, restartB.right + 12 + btnW, by + btnH };
    std::wstring bl;
    ToWide(bl, "Back");
    DrawButton(s, mem, backB, bl, s->fontNormal, false);
    AddRegion(s, ACT_BACK, backB);
    RECT rulesB{ backB.right + 12, by, backB.right + 12 + btnW, by + btnH };
    std::wstring rul;
    ToWide(rul, "Rules");
    DrawButton(s, mem, rulesB, rul, s->fontNormal, false);
    AddRegion(s, ACT_RULES, rulesB);

    // Game-over banner
    if (s->engine && s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        RECT banner{ win.left + pad + 40, win.top + (win.bottom - win.top)/2 - 40, win.right - pad - 40, win.top + (win.bottom - win.top)/2 + 40 };
        FillRect(mem, &banner, s->gdi.brushPanel);
        HPEN bp = (HPEN)SelectObject(mem, s->gdi.penGold);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, banner.left, banner.top, banner.right, banner.bottom, 12, 12);
        SelectObject(mem, bp);
        std::wstring gm;
        ToWide(gm, s->engine->get_status_message());
        RECT gmR{ banner.left + 16, banner.top, banner.right - 16, banner.bottom };
        DrawTextW2(mem, gm, gmR, s->fontBig, gui::C_GOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static void DrawSettings(AppState* s, HDC mem, const RECT& win) {
    s->regions.clear();
    int pad = gui::PANEL_PAD;
    int y = win.top + pad;
    RECT titleR{ win.left + pad, y, win.right - pad, y + 36 };
    std::wstring t;
    ToWide(t, "Settings");
    DrawTextW2(mem, t, titleR, s->fontTitle, gui::C_TEXT, DT_LEFT | DT_SINGLELINE);
    y += 56;
    RECT toggleR{ win.left + pad, y, win.left + pad + 260, y + gui::BTN_H };
    std::wstring lbl;
    ToWide(lbl, s->reduceMotion ? "Reduce motion: ON" : "Reduce motion: OFF");
    DrawButton(s, mem, toggleR, lbl, s->fontNormal, false);
    AddRegion(s, ACT_TOGGLE_MOTION, toggleR);
    y += gui::BTN_H + 20;
    RECT backB{ win.left + pad, y, win.left + pad + 140, y + gui::BTN_H };
    std::wstring bl;
    ToWide(bl, "Back");
    DrawButton(s, mem, backB, bl, s->fontNormal, false);
    AddRegion(s, ACT_BACK, backB);
}

static void humanMoveDone(HWND hwnd) {
    AppState* s = GetState(hwnd);
    if (!s || !s->engine) return;
    s->aiTurnIndex = 1 - s->aiTurnIndex;
    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        KillTimer(hwnd, AI_TIMER_ID);
        s->aiThinking = false; s->aiReady = false;
        s->statusText = s->engine->get_status_message();
        if (!s->gameOverShown) {
            s->gameOverShown = true;
            std::string m = s->engine->get_status_message();
            if (m.empty()) m = "Game over.";
            MessageBoxA(hwnd, m.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
        }
        return;
    }
    auto& cur = s->engine->get_current_player();
    if (cur.get_type() == bgf::PlayerType::HUMAN) {
        KillTimer(hwnd, AI_TIMER_ID);
        s->aiThinking = false; s->aiReady = false;
        s->statusText = "Turn: " + s->engine->get_current_player().get_name() + " (" + std::string(1, s->engine->get_current_player().get_symbol()) + ")";
        return;
    }
    SetTimer(hwnd, AI_TIMER_ID, 40, nullptr);
}

static void StartGame(HWND hwnd, size_t index) {
    AppState* s = GetState(hwnd);
    if (!s || index >= s->games.size()) return;
    s->selectedGame = index;
    auto desc = s->games[index];
    s->curDesc = desc;
    auto syms = desc->symbols();
    auto board = desc->makeBoard();

    if (s->p1Field.text.empty()) s->p1Field.text = "Player 1";
    if (s->p2Field.text.empty()) s->p2Field.text = "Player 2";

    bgf::PlayerType t1 = ToPlayerType(s->setupP1Type);
    bgf::PlayerType t2 = ToPlayerType(s->setupP2Type);
    auto p1 = desc->makePlayer(s->p1Field.text, syms[0], t1);
    auto p2 = desc->makePlayer(s->p2Field.text, syms[1], t2);
    s->players[0] = p1;
    s->players[1] = p2;

    s->engine = std::make_unique<bgf::GameEngine<char>>( board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    s->gameOverShown = false;
    s->aiTurnIndex = 0;
    s->statusText = "";
    s->statusRed = false;

    RECT rc; GetClientRect(hwnd, &rc);
    int pad = gui::PANEL_PAD;
    int hudH = 96;
    int btnH = gui::BTN_H;
    RECT boardArea{ rc.left + pad, rc.top + pad + 30 + 8 + hudH - 40 + 12, rc.right - pad, rc.bottom - pad - btnH - 12 };
    s->boardView.setBounds(boardArea.left, boardArea.top, boardArea.right - boardArea.left, boardArea.bottom - boardArea.top);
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
                    s->aiTurnIndex = 1 - s->aiTurnIndex;
                    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                        s->statusText = s->engine->get_status_message();
                        if (!s->gameOverShown) {
                            s->gameOverShown = true;
                            std::string msg = s->engine->get_status_message();
                            if (msg.empty()) msg = "Game over.";
                            MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
                        }
                    } else {
                        SetTimer(hwnd, AI_TIMER_ID, 40, nullptr);
                    }
                }
            }
        } else {
            invalidateWhole(hwnd);
        }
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
            s->aiTurnIndex = 1 - s->aiTurnIndex;
            if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                s->statusText = s->engine->get_status_message();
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

    s->aiThinking = true;
    s->aiReady = false;
    auto sim = s->engine->get_board().clone();
    auto aiPlayer = s->players[s->aiTurnIndex];
    aiPlayer->set_board_ptr(sim.get());
    s->aiThread = std::thread([sim = std::move(sim), aiPlayer, s]() mutable {
        auto m = aiPlayer->choose_move();
        s->aiPendingMove = m;
        aiPlayer->set_board_ptr(&s->engine->get_board());
        s->aiReady.store(true, std::memory_order_release);
    });
    invalidateWhole(hwnd);
}

static void HandleAction(HWND hwnd, int action) {
    AppState* s = GetState(hwnd);
    if (!s) return;
    switch (action) {
    case ACT_RESTART: StartGame(hwnd, s->selectedGame); break;
    case ACT_BACK:
        s->screen = Screen::Home;
        SetTimer(hwnd, TICK_TIMER_ID, 16, nullptr);
        s->p1Field.focused = s->p2Field.focused = false;
        invalidateWhole(hwnd);
        break;
    case ACT_SETTINGS:
        s->screen = Screen::Settings;
        invalidateWhole(hwnd);
        break;
    case ACT_START: StartGame(hwnd, s->selectedGame); break;
    case ACT_TOGGLE_MOTION:
        s->reduceMotion = !s->reduceMotion;
        if (s->engine) s->boardView.setReduceMotion(s->reduceMotion);
        invalidateWhole(hwnd);
        break;
    case ACT_RULES:
        if (s->curDesc) {
            std::string r = s->curDesc->rulesText();
            std::wstring w;
            ToWide(w, r);
            MessageBoxW(hwnd, w.c_str(), L"Rules", MB_OK | MB_ICONINFORMATION);
        }
        break;
    case ACT_TYPE_P1_HUMAN: s->setupP1Type = 0; invalidateWhole(hwnd); break;
    case ACT_TYPE_P1_RANDOM: s->setupP1Type = 1; invalidateWhole(hwnd); break;
    case ACT_TYPE_P1_AI: s->setupP1Type = 2; invalidateWhole(hwnd); break;
    case ACT_TYPE_P2_HUMAN: s->setupP2Type = 0; invalidateWhole(hwnd); break;
    case ACT_TYPE_P2_RANDOM: s->setupP2Type = 1; invalidateWhole(hwnd); break;
    case ACT_TYPE_P2_AI: s->setupP2Type = 2; invalidateWhole(hwnd); break;
    case ACT_FOCUS_P1_NAME:
        s->p1Field.focused = true; s->p2Field.focused = false;
        invalidateWhole(hwnd);
        break;
    case ACT_FOCUS_P2_NAME:
        s->p1Field.focused = false; s->p2Field.focused = true;
        invalidateWhole(hwnd);
        break;
    default:
        if (action >= 1000 && action < 1000 + (int)s->games.size()) {
            s->selectedGame = action - 1000;
            s->curDesc = s->games[action - 1000];
            s->p1Field.text = "Player 1";
            s->p2Field.text = "Player 2";
            s->p1Field.focused = false; s->p2Field.focused = false;
            s->screen = Screen::Setup;
            invalidateWhole(hwnd);
        }
        break;
    }
}

static BackBuffer s_bb;

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        AppState* s = reinterpret_cast<AppState*>(((LPCREATESTRUCTA)lParam)->lpCreateParams);
        s->hinst = ((LPCREATESTRUCTA)lParam)->hInstance;
        s->hwnd = hwnd;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)s);
        BuildGameList(s);
        CreateFonts(s);
        s->screen = Screen::Home;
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

    case WM_KEYDOWN:
        if (wParam == VK_F3) {
            AppState* s = GetState(hwnd);
            if (s) { s->showPaintMs = !s->showPaintMs; invalidateWhole(hwnd); }
            return 0;
        }
        break;

    case WM_LBUTTONDOWN: {
        AppState* s = GetState(hwnd);
        if (!s) break;
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        if (s->screen == Screen::Play && s->engine) {
            if (s->boardView.onLButtonDown(x, y)) return 0;
        }
        for (auto& reg : s->regions) {
            if (x >= reg.rect.left && x < reg.rect.right && y >= reg.rect.top && y < reg.rect.bottom) {
                HandleAction(hwnd, reg.action);
                return 0;
            }
        }
        break;
    }

    case WM_MOUSEMOVE: {
        AppState* s = GetState(hwnd);
        if (!s) break;
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        if (s->screen == Screen::Home) {
            int newHover = -1;
            for (auto& reg : s->regions) {
                if (reg.action >= 1000 && reg.action < 1000 + (int)s->games.size() &&
                    x >= reg.rect.left && x < reg.rect.right && y >= reg.rect.top && y < reg.rect.bottom) {
                    newHover = reg.action - 1000;
                    break;
                }
            }
            if (newHover != s->hoverCard) {
                s->hoverCard = newHover;
                invalidateWhole(hwnd);
            }
        } else if (s->screen == Screen::Play && s->engine) {
            s->boardView.onMouseMove(x, y);
        }
        break;
    }

    case WM_CHAR: {
        AppState* s = GetState(hwnd);
        if (!s || s->screen != Screen::Setup) break;
        TextField* f = nullptr;
        if (s->p1Field.focused) f = &s->p1Field;
        else if (s->p2Field.focused) f = &s->p2Field;
        if (!f) break;
        if (wParam == 8) { if (!f->text.empty()) f->text.pop_back(); }
        else if (wParam >= 32 && wParam < 127 && f->text.size() < 60) { f->text.push_back((char)wParam); }
        invalidateWhole(hwnd);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int cx = rc.right - rc.left, cy = rc.bottom - rc.top;

        BackBuffer::ensure(s_bb, hdc, cx, cy);

        AppState* s = GetState(hwnd);
        if (s) {
            auto t0 = std::chrono::high_resolution_clock::now();
            FillRect(s_bb.dc, &rc, s->gdi.brushBackground);
            switch (s->screen) {
            case Screen::Home: DrawHome(s, s_bb.dc, rc); break;
            case Screen::Setup: DrawSetup(s, s_bb.dc, rc); break;
            case Screen::Play: DrawPlay(s, s_bb.dc, rc); break;
            case Screen::Settings: DrawSettings(s, s_bb.dc, rc); break;
            }
            auto t1 = std::chrono::high_resolution_clock::now();
            s->lastPaintMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

            if (s->showPaintMs) {
                wchar_t title[128];
                swprintf_s(title, L"FCAI Board Games - paint %.2f ms", s->lastPaintMs);
                SetWindowTextW(hwnd, title);
            }
        }

        BitBlt(hdc, ps.rcPaint.left, ps.rcPaint.top,
               ps.rcPaint.right - ps.rcPaint.left,
               ps.rcPaint.bottom - ps.rcPaint.top,
               s_bb.dc, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DESTROY:
        KillTimer(hwnd, AI_TIMER_ID);
        KillTimer(hwnd, TICK_TIMER_ID);
        AppState* s = GetState(hwnd);
        if (s) DestroyFonts(s);
        BackBuffer::release(s_bb);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

static AppState* g_appState = nullptr;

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
        0, "FCAIGameWindow", "FCAI Board Games",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 800,
        nullptr, nullptr, hInstance, s);
    if (!hwnd) { delete s; return 1; }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    BackBuffer::release(s_bb);
    delete s;
    return static_cast<int>(msg.wParam);
}
