#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <map>

namespace gui {

// Dark neon theme: deep navy background with cyan/gold accents
inline constexpr COLORREF C_BACKGROUND  = RGB(0x0A, 0x0E, 0x1A);   // deep navy
inline constexpr COLORREF C_PANEL       = RGB(0x12, 0x18, 0x2B);   // panel dark
inline constexpr COLORREF C_CELL        = RGB(0x1A, 0x22, 0x36);   // cell dark
inline constexpr COLORREF C_BORDER      = RGB(0x3A, 0x4A, 0x6A);   // muted slate border
inline constexpr COLORREF C_HOVER       = RGB(0x00, 0xD4, 0xFF);   // bright cyan hover
inline constexpr COLORREF C_GOLD        = RGB(0xFF, 0xD7, 0x00);   // gold accent
inline constexpr COLORREF C_TEXT        = RGB(0xE0, 0xE6, 0xED);   // off-white text
inline constexpr COLORREF C_MUTED       = RGB(0x8B, 0x9A, 0xB0);   // muted blue-gray
inline constexpr COLORREF C_PLAYER1     = RGB(0x00, 0xD4, 0xFF);   // cyan
inline constexpr COLORREF C_PLAYER2     = RGB(0xFF, 0x6B, 0x6B);   // coral red
inline constexpr COLORREF C_CELL_SHADOW = RGB(0x05, 0x08, 0x12);   // near-black shadow
inline constexpr COLORREF C_INVALID     = RGB(0x1F, 0x26, 0x3A);   // darker invalid cell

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
