#define NOMINMAX
#include <windows.h>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "FiveByFiveBoard.h"
#include "FiveByFivePlayer.h"
using namespace std;

HWND cells[5][5];
HWND statusText;
HFONT bigFont;
unique_ptr<bgf::GameEngine<char>> game;

void updateScreen(HWND hwnd) {
    vector<vector<char>> board = game->get_board().get_display_matrix();
    bool isOver = (game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {
            char text[2] = { board[r][c], '\0' };
            SetWindowTextA(cells[r][c], text);
            EnableWindow(cells[r][c], !isOver);
        }
    }

    string scores = "   (X: " + to_string(FiveByFiveBoard::countThrees(board, 'X')) +
                    "  O: " + to_string(FiveByFiveBoard::countThrees(board, 'O')) + ")";

    if (isOver) {
        string msg = game->get_status_message() + scores;
        SetWindowTextA(statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        string turn = "Turn: " + game->get_current_player().get_name() + scores;
        SetWindowTextA(statusText, turn.c_str());
    }
}

void startGame(HWND hwnd, bool vsAI) {
    auto board = make_shared<FiveByFiveBoard>();
    auto p1 = make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
    shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = make_shared<FiveByFiveSmartPlayer>("Smart AI", 'O');
    }
    else {
        p2 = make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }
    game = make_unique<bgf::GameEngine<char>>(board, array<shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    updateScreen(hwnd);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        CreateWindowA("BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)2, nullptr, nullptr);

        statusText = CreateWindowA("STATIC", "Turn: Player X", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 360, 25, hwnd, nullptr, nullptr, nullptr);

        bigFont = CreateFontA(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        for (int r = 0; r < 5; r++) {
            for (int c = 0; c < 5; c++) {
                int id = 100 + r * 5 + c;
                cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 72, 95 + r * 72, 70, 70,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(cells[r][c], WM_SETFONT, (WPARAM)bigFont, TRUE);
            }
        }

        startGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) startGame(hwnd, true);
        if (id == 2) startGame(hwnd, false);

        if (id >= 100 && id <= 124) {
            int row = (id - 100) / 5;
            int col = (id - 100) % 5;
            char sym = game->get_current_player().get_symbol();

            if (game->submit_move(bgf::Move<char>(row, col, sym))) {
                updateScreen(hwnd);
                if (game->get_status() == bgf::GameStatus::IN_PROGRESS) {
                    game->step_ai();
                    updateScreen(hwnd);
                }
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    srand(time(0));

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FiveByFiveWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("FiveByFiveWindow", "5x5 Tic-Tac-Toe",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 415, 535,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0)) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return 0;
}