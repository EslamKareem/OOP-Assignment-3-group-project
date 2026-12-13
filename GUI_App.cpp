#include "GUI_App.h"
#include <commctrl.h>
using namespace gui;

GUIApp::GUIApp(HINSTANCE hInstance) : hinst_(hInstance) {}

GUIApp::~GUIApp() {
    destroyFonts();
}

int GUIApp::run() {
    if (!registerClass()) return 1;
    if (!createWindow()) return 1;
    ShowWindow(hwnd_, SW_SHOWDEFAULT);
    UpdateWindow(hwnd_);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}

bool GUIApp::registerClass() {
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hinst_;
    wc.hCursor = nullptr;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "FCAIGameWindow";
    return RegisterClassExA(&wc) != 0;
}

bool GUIApp::createWindow() {
    hwnd_ = CreateWindowExA(
        0,
        "FCAIGameWindow",
        "FCAI Board Games",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, cx_, cy_,
        nullptr, nullptr, hinst_, this);
    if (!hwnd_) return false;
    SetWindowLongPtrA(hwnd_, GWLP_USERDATA, (LONG_PTR)this);
    createFonts();
    return true;
}

void GUIApp::createFonts() {
    fontTitle_ = CreateFontW(FONT_TITLE, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    fontBig_ = CreateFontW(FONT_BIG, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    fontNormal_ = CreateFontW(FONT_NORMAL, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    fontSmall_ = CreateFontW(FONT_SMALL, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
}

void GUIApp::destroyFonts() {
    if (fontTitle_) DeleteObject(fontTitle_);
    if (fontBig_) DeleteObject(fontBig_);
    if (fontNormal_) DeleteObject(fontNormal_);
    if (fontSmall_) DeleteObject(fontSmall_);
}

LRESULT CALLBACK GUIApp::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        LPCREATESTRUCTA cs = reinterpret_cast<LPCREATESTRUCTA>(lParam);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
        return 0;
    }
    GUIApp* app = reinterpret_cast<GUIApp*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    if (!app) return DefWindowProcA(hwnd, msg, wParam, lParam);

    switch (msg) {
    case WM_CREATE: return app->onCreate(hwnd, reinterpret_cast<LPCREATESTRUCTA>(lParam));
    case WM_DESTROY: return app->onDestroy();
    case WM_PAINT: return app->onPaint(hwnd);
    case WM_SIZE: return app->onSize(wParam, lParam);
    case WM_COMMAND: return app->onCommand(wParam, lParam);
    case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

LRESULT GUIApp::onCreate(HWND hwnd, LPCREATESTRUCTA cs) {
    return 0;
}

LRESULT GUIApp::onPaint(HWND hwnd) {
    paintDoubleBuffered(hwnd);
    return 0;
}

LRESULT GUIApp::onDestroy() {
    destroyFonts();
    PostQuitMessage(0);
    return 0;
}

LRESULT GUIApp::onSize(WPARAM wParam, LPARAM lParam) {
    cx_ = LOWORD(lParam);
    cy_ = HIWORD(lParam);
    return 0;
}

LRESULT GUIApp::onCommand(WPARAM wParam, LPARAM lParam) {
    return 0;
}

void GUIApp::paintDoubleBuffered(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc; GetClientRect(hwnd, &rc);
    int cx = rc.right - rc.left;
    int cy = rc.bottom - rc.top;

    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, cx, cy);
    HBITMAP oldBmp = (HBITMAP)SelectObject(mem, bmp);

    HBRUSH bg = CreateSolidBrush(gui::C_BACKGROUND);
    FillRect(mem, &rc, bg);
    DeleteObject(bg);

    drawHome(mem, cx, cy);

    BitBlt(hdc, 0, 0, cx, cy, mem, 0, 0, SRCCOPY);

    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);

    EndPaint(hwnd, &ps);
}

void GUIApp::drawHome(HDC mem, int cx, int cy) {
    (void)cx; (void)cy;
    SetBkMode(mem, TRANSPARENT);

    SelectObject(mem, fontTitle_);
    SetTextColor(mem, gui::C_TEXT);
    TextOutW(mem, gui::PANEL_PAD, gui::PANEL_PAD, L"FCAI Board Games", 17);

    SelectObject(mem, fontNormal_);
    SetTextColor(mem, gui::C_MUTED);
    TextOutW(mem, gui::PANEL_PAD, gui::PANEL_PAD + 40,
        L"Eleven premium dark tabletop games", 34);

    int btnX = gui::PANEL_PAD, btnY = gui::PANEL_PAD + 90;
    HBRUSH btnBrush = CreateSolidBrush(gui::C_PANEL);
    RECT btn{ btnX, btnY, btnX + 200, btnY + gui::BTN_H };
    FillRect(mem, &btn, btnBrush);
    DeleteObject(btnBrush);
    HPEN pen = CreatePen(PS_SOLID, gui::CELL_BORDER, gui::C_BORDER);
    HPEN oldPen = (HPEN)SelectObject(mem, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(mem, GetStockObject(NULL_BRUSH));
    RoundRect(mem, btn.left, btn.top, btn.right, btn.bottom, 8, 8);
    SelectObject(mem, oldPen);
    SelectObject(mem, oldBrush);
    DeleteObject(pen);
    SelectObject(mem, fontBig_);
    SetTextColor(mem, gui::C_TEXT);
    TextOutW(mem, btnX + 20, btnY + 10, L"Play", 4);

    int startY = btnY + gui::BTN_H + 40;
    int cols = 3, rows = 4;
    int cardW = 200, cardH = 110, gap = 16;
    const wchar_t* labels[11] = { L"SUS", L"Four in a Row", L"5x5 Tic-Tac-Toe", L"Word Tic-Tac-Toe",
        L"Misere", L"Diamond", L"4x4 Tic-Tac-Toe", L"Pyramid", L"Numerical", L"Obstacles", L"Infinity" };
    SelectObject(mem, fontNormal_);
    SetTextColor(mem, gui::C_TEXT);
    for (int i = 0; i < 11; ++i) {
        int col = i % cols, row = i / cols;
        int x = gui::PANEL_PAD + col * (cardW + gap);
        int y = startY + row * (cardH + gap);
        HBRUSH cardBrush = CreateSolidBrush(gui::C_PANEL);
        RECT card{ x, y, x + cardW, y + cardH };
        FillRect(mem, &card, cardBrush);
        DeleteObject(cardBrush);
        RoundRect(mem, x, y, x + cardW, y + cardH, 8, 8);
        RECT glyph{ x + 16, y + 14, x + 16 + 64, y + 14 + 64 };
        HBRUSH glyphBrush = CreateSolidBrush(gui::C_CELL);
        FillRect(mem, &glyph, glyphBrush);
        DeleteObject(glyphBrush);
        HPEN p2 = CreatePen(PS_SOLID, gui::CELL_BORDER, gui::C_BORDER);
        HPEN op2 = (HPEN)SelectObject(mem, p2);
        SelectObject(mem, GetStockObject(NULL_BRUSH));
        RoundRect(mem, glyph.left, glyph.top, glyph.right, glyph.bottom, 4, 4);
        SelectObject(mem, op2);
        DeleteObject(p2);
        int len = lstrlenW(labels[i]);
        TextOutW(mem, x + 96, y + 16, labels[i], len);
        SetTextColor(mem, gui::C_MUTED);
        TextOutW(mem, x + 96, y + 42, L"2 players  \u00b7  placeholder", 25);
        SetTextColor(mem, gui::C_TEXT);
    }
}
