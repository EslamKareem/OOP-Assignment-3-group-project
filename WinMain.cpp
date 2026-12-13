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

#include "BoardGame_Framework.h"
#include "GUI_Theme.h"
#include "GUI_GameDescriptor.h"
#include "GUI_GameDescriptors.h"
#include "GUI_BoardView.h"

using namespace gui;

enum class Screen { Home, Setup, Play, Settings };

constexpr UINT_PTR AI_TIMER_ID = 1;

struct AppState {
    HINSTANCE hinst = nullptr;
    HWND hwnd = nullptr;
    Screen screen = Screen::Home;

    std::vector<std::shared_ptr<GameDescriptor>> games;
    size_t selectedGame = 0;

    std::unique_ptr<bgf::GameEngine<char>> engine;
    BoardView boardView;

    char p1Name[64] = "Player 1";
    char p2Name[64] = "Player 2";
    int p1Type = 0;
    int p2Type = 0;

    HWND p1Edit = nullptr;
    HWND p2Edit = nullptr;
    HWND p1Combo = nullptr;
    HWND p2Combo = nullptr;

    std::string statusText;
    bool statusRed = false;
    int shakeLeft = 0;
    int shakeDir = 1;

    bool reduceMotion = false;
};

static AppState* GetState(HWND hwnd) {
    return reinterpret_cast<AppState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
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
}

static bgf::PlayerType ToPlayerType(int t) {
    if (t == 0) return bgf::PlayerType::HUMAN;
    if (t == 1) return bgf::PlayerType::RANDOM;
    return bgf::PlayerType::AI;
}

static void StartGame(HWND hwnd, size_t index) {
    AppState* s = GetState(hwnd);
    if (!s || index >= s->games.size()) return;
    s->selectedGame = index;
    auto desc = s->games[index];
    auto syms = desc->symbols();
    auto board = desc->makeBoard();

    bgf::PlayerType t1 = ToPlayerType(s->p1Type);
    bgf::PlayerType t2 = ToPlayerType(s->p2Type);
    auto p1 = desc->makePlayer(s->p1Name, syms[0], t1);
    auto p2 = desc->makePlayer(s->p2Name, syms[1], t2);

    s->engine = std::make_unique<bgf::GameEngine<char>>( board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);

    RECT rc; GetClientRect(hwnd, &rc);
    s->boardView.setBounds(rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top);
    s->boardView.setDescriptor(*desc);
    s->boardView.setBoard(board->get_display_matrix());
    s->boardView.setReduceMotion(s->reduceMotion);
    s->boardView.setCurrentSymbol(s->engine->get_current_player().get_symbol());
    s->boardView.setCallbacks(BoardViewCallbacks{
        [hwnd](int r, int c) {
            AppState* st = GetState(hwnd);
            if (!st || !st->engine) return;
            char sym = st->engine->get_current_player().get_symbol();
            if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
            bgf::Move<char> move(r, c, sym);
            if (!st->engine->submit_move(move)) {
                st->shakeLeft = 6;
                st->shakeDir = 1;
                st->statusText = "Invalid move.";
                st->statusRed = true;
            } else {
                st->statusRed = false;
                st->statusText = "";
                st->boardView.setBoard(st->engine->get_board().get_display_matrix());
                st->boardView.setCurrentSymbol(st->engine->get_current_player().get_symbol());
                if (st->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
                    st->statusText = st->engine->get_status_message();
                } else if (st->engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    SetTimer(hwnd, AI_TIMER_ID, 700, nullptr);
                }
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        },
        nullptr, nullptr, nullptr, nullptr
    });
    s->screen = Screen::Play;
}

static void OnAiTimer(HWND hwnd) {
    AppState* s = GetState(hwnd);
    if (!s || !s->engine) return;
    bool ok = s->engine->step_ai();
    if (ok) {
        s->boardView.setBoard(s->engine->get_board().get_display_matrix());
        s->boardView.setCurrentSymbol(s->engine->get_current_player().get_symbol());
        if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
            KillTimer(hwnd, AI_TIMER_ID);
            s->statusText = s->engine->get_status_message();
        } else if (s->engine->get_current_player().get_type() == bgf::PlayerType::HUMAN) {
            KillTimer(hwnd, AI_TIMER_ID);
        }
    } else {
        KillTimer(hwnd, AI_TIMER_ID);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

static void ShowGameOver(HWND hwnd) {
    AppState* s = GetState(hwnd);
    if (!s || !s->engine) return;
    std::string msg = s->engine->get_status_message();
    if (msg.empty()) msg = "Game over.";
    MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        AppState* s = reinterpret_cast<AppState*>( ((LPCREATESTRUCTA)lParam)->lpCreateParams );
        s->hinst = ((LPCREATESTRUCTA)lParam)->hInstance;
        s->hwnd = hwnd;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)s);
        BuildGameList(s);
        s->screen = Screen::Home;
        return 0;
    }

    case WM_TIMER: {
        if (wParam == AI_TIMER_ID) OnAiTimer(hwnd);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        AppState* s = GetState(hwnd);
        if (!s) break;
        if (id >= 1000 && id < 1000 + (int)s->games.size()) {
            StartGame(hwnd, (size_t)(id - 1000));
            return 0;
        }
        switch (id) {
        case 2000: StartGame(hwnd, s->selectedGame); return 0;
        case 2001: s->screen = Screen::Home; InvalidateRect(hwnd,nullptr,FALSE); return 0;
        case 2002: s->screen = Screen::Settings; InvalidateRect(hwnd,nullptr,FALSE); return 0;
        case 2003: StartGame(hwnd, s->selectedGame); return 0;
        case 2004: s->reduceMotion = !s->reduceMotion; if (s->engine) s->boardView.setReduceMotion(s->reduceMotion); return 0;
        }
        break;
    }

    case WM_LBUTTONDOWN: {
        AppState* s = GetState(hwnd);
        if (s && s->screen == Screen::Play && s->engine) {
            int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
            if (s->boardView.onLButtonDown(x, y)) return 0;
        }
        break;
    }

    case WM_MOUSEMOVE: {
        AppState* s = GetState(hwnd);
        if (s && s->screen == Screen::Play) {
            s->boardView.onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        }
        break;
    }

    case WM_SIZE: {
        AppState* s = GetState(hwnd);
        if (s && s->screen == Screen::Play && s->engine) {
            RECT rc; GetClientRect(hwnd, &rc);
            s->boardView.setBounds(rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top);
        }
        break;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int cx = rc.right - rc.left, cy = rc.bottom - rc.top;

        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, cx, cy);
        HBITMAP oldBmp = (HBITMAP)SelectObject(mem, bmp);
        HBRUSH bg = CreateSolidBrush(gui::C_BACKGROUND);
        FillRect(mem, &rc, bg); DeleteObject(bg);

        AppState* s = GetState(hwnd);
        if (s && s->screen == Screen::Play && s->engine) s->boardView.paint(mem);

        BitBlt(hdc, 0, 0, cx, cy, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY: {
        KillTimer(hwnd, AI_TIMER_ID);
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
        0, "FCAIGameWindow", "FCAI Board Games",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1000, 750,
        nullptr, nullptr, hInstance, s);
    if (!hwnd) { delete s; return 1; }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    delete s;
    return static_cast<int>(msg.wParam);
}
