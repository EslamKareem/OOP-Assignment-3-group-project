#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <map>

namespace gui {

inline constexpr COLORREF C_BACKGROUND  = RGB(0x0B, 0x10, 0x20);
inline constexpr COLORREF C_PANEL       = RGB(0x15, 0x1B, 0x2E);
inline constexpr COLORREF C_CELL        = RGB(0x1A, 0x22, 0x36);
inline constexpr COLORREF C_BORDER      = RGB(0x2B, 0x35, 0x50);
inline constexpr COLORREF C_HOVER       = RGB(0x7C, 0x5C, 0xFF);
inline constexpr COLORREF C_GOLD        = RGB(0xF5, 0xC4, 0x51);
inline constexpr COLORREF C_TEXT        = RGB(0xEA, 0xEA, 0xEA);
inline constexpr COLORREF C_MUTED       = RGB(0x8B, 0x93, 0xA7);
inline constexpr COLORREF C_PLAYER1     = RGB(0x3D, 0xDC, 0x97);
inline constexpr COLORREF C_PLAYER2     = RGB(0xF0, 0x52, 0x3D);
inline constexpr COLORREF C_CELL_SHADOW = RGB(0x0A, 0x0F, 0x1E);
inline constexpr COLORREF C_INVALID     = RGB(0x24, 0x2C, 0x44);

inline constexpr wchar_t FONT_FACE[] = L"Segoe UI";
inline constexpr wchar_t FONT_FACE_FALLBACK[] = L"Arial";
inline constexpr int FONT_TITLE  = 30;
inline constexpr int FONT_BIG    = 20;
inline constexpr int FONT_NORMAL = 15;
inline constexpr int FONT_SMALL  = 12;

inline constexpr int CELL_BORDER = 1;
inline constexpr int CELL_SHADOW = 3;
inline constexpr int PANEL_PAD   = 24;
inline constexpr int BTN_H       = 40;

// Cached GDI objects: create once, reuse every frame, destroy on cleanup.
struct CachedGDI {
    HBRUSH brushBackground = nullptr;
    HBRUSH brushPanel      = nullptr;
    HBRUSH brushCell       = nullptr;
    HBRUSH brushCellHover  = nullptr;
    HBRUSH brushCellGold   = nullptr;
    HBRUSH brushInvalid    = nullptr;
    HBRUSH brushCellShadow = nullptr;
    HBRUSH brushGold       = nullptr;
    HPEN   penBorder       = nullptr;
    HPEN   penCellBorder   = nullptr;
    HPEN   penGold         = nullptr;
    HPEN   penHover        = nullptr;
    HPEN   penCellShadow   = nullptr;
    HFONT  fontTitle       = nullptr;
    HFONT  fontBig         = nullptr;
    HFONT  fontNormal      = nullptr;
    HFONT  fontSmall       = nullptr;
    std::map<int, HFONT> fontCache;

    CachedGDI();
    ~CachedGDI();
    HFONT getFont(int px);
};

} // namespace gui
