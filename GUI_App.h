#pragma once
#include "GUI_Theme.h"
#include <windows.h>
#include <string>

class GUIApp {
public:
    GUIApp(HINSTANCE hInstance);
    ~GUIApp();
    int run();

private:
    HINSTANCE hinst_ = nullptr;
    HWND hwnd_ = nullptr;
    HFONT fontTitle_ = nullptr;
    HFONT fontBig_ = nullptr;
    HFONT fontNormal_ = nullptr;
    HFONT fontSmall_ = nullptr;
    int cx_ = 900;
    int cy_ = 700;

    bool registerClass();
    bool createWindow();
    void createFonts();
    void destroyFonts();

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT onCreate(HWND hwnd, LPCREATESTRUCTA cs);
    LRESULT onDestroy();
    LRESULT onPaint(HWND hwnd);
    LRESULT onSize(WPARAM wParam, LPARAM lParam);
    LRESULT onCommand(WPARAM wParam, LPARAM lParam);

    void paintDoubleBuffered(HWND hwnd);
    void drawHome(HDC mem, int cx, int cy);
};
