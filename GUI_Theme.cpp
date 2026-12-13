#include "GUI_Theme.h"

namespace gui {

CachedGDI::CachedGDI() {
    brushBackground = CreateSolidBrush(C_BACKGROUND);
    brushPanel      = CreateSolidBrush(C_PANEL);
    brushCell       = CreateSolidBrush(C_CELL);
    brushCellHover  = CreateSolidBrush(C_HOVER);
    brushCellGold   = CreateSolidBrush(C_GOLD);
    brushInvalid    = CreateSolidBrush(C_INVALID);
    brushCellShadow = CreateSolidBrush(C_CELL_SHADOW);
    brushGold       = CreateSolidBrush(C_GOLD);
    penBorder       = CreatePen(PS_SOLID, CELL_BORDER, C_BORDER);
    penCellBorder   = CreatePen(PS_SOLID, CELL_BORDER, C_BORDER);
    penGold         = CreatePen(PS_SOLID, 2, C_GOLD);
    penHover        = CreatePen(PS_SOLID, 1, C_HOVER);
    penCellShadow   = CreatePen(PS_SOLID, 1, C_CELL_SHADOW);
    fontTitle       = CreateFontW(-FONT_TITLE, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    fontBig         = CreateFontW(-FONT_BIG, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    fontNormal      = CreateFontW(-FONT_NORMAL, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    fontSmall       = CreateFontW(-FONT_SMALL, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
}

CachedGDI::~CachedGDI() {
    if (brushBackground) DeleteObject(brushBackground);
    if (brushPanel)      DeleteObject(brushPanel);
    if (brushCell)       DeleteObject(brushCell);
    if (brushCellHover)  DeleteObject(brushCellHover);
    if (brushCellGold)   DeleteObject(brushCellGold);
    if (brushInvalid)    DeleteObject(brushInvalid);
    if (brushCellShadow) DeleteObject(brushCellShadow);
    if (brushGold)       DeleteObject(brushGold);
    if (penBorder)       DeleteObject(penBorder);
    if (penCellBorder)   DeleteObject(penCellBorder);
    if (penGold)         DeleteObject(penGold);
    if (penHover)        DeleteObject(penHover);
    if (penCellShadow)   DeleteObject(penCellShadow);
    if (fontTitle)       DeleteObject(fontTitle);
    if (fontBig)         DeleteObject(fontBig);
    if (fontNormal)      DeleteObject(fontNormal);
    if (fontSmall)       DeleteObject(fontSmall);
    for (auto& kv : fontCache) {
        if (kv.second) DeleteObject(kv.second);
    }
}

HFONT CachedGDI::getFont(int px) {
    auto it = fontCache.find(px);
    if (it != fontCache.end() && it->second) return it->second;
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, FONT_FACE);
    fontCache[px] = f;
    return f;
}

} // namespace gui
