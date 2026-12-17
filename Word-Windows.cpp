#define NOMINMAX
#include <windows.h>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "WordBoard.h"
#include "WordPlayer.h"
using namespace std;

HWND cells[3][3];
HWND statusText;
HWND letterBox;
HFONT bigFont;
unique_ptr<bgf::GameEngine<char>> game;

void updateScreen(HWND hwnd) {
    vector<vector<char>> board = game->get_board().get_display_matrix();
    bool isOver = (game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            char text[2] = { board[r][c], '\0' };
            SetWindowTextA(cells[r][c], text);
            EnableWindow(cells[r][c], !isOver);
        }
    }

    if (isOver) {
        string msg = game->get_status_message();
        SetWindowTextA(statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        string turn = "Turn: " + game->get_current_player().get_name();
        SetWindowTextA(statusText, turn.c_str());
    }
}

void startGame(HWND hwnd, int mode) {
    auto board = make_shared<WordBoard>();
    if (!WordBoard::dictionaryLoaded()) {
        MessageBoxA(hwnd, "dic.txt was not found, put it next to the program.", "Warning", MB_OK);
    }

    auto p1 = make_shared<bgf::Player<char>>("Player 1", '1', bgf::PlayerType::HUMAN);
    shared_ptr<bgf::Player<char>> p2;
    if (mode == 1) {
        p2 = make_shared<WordSmartPlayer>("Smart AI", '2');
    }
    else if (mode == 2) {
        p2 = make_shared<WordRandomPlayer>("Random PC", '2');
    }
    else {
        p2 = make_shared<bgf::Player<char>>("Player 2", '2', bgf::PlayerType::HUMAN);
    }
    game = make_unique<bgf::GameEngine<char>>(board, array<shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    updateScreen(hwnd);
}

char readLetter() {
    char text[8] = {};
    GetWindowTextA(letterBox, text, 8);
    if (!isalpha(text[0])) return 0;
    return toupper(text[0]);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        CreateWindowA("BUTTON", "Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 100, 35, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "Human vs Random", WS_VISIBLE | WS_CHILD,
            125, 15, 110, 35, hwnd, (HMENU)2, nullptr, nullptr);
        CreateWindowA("BUTTON", "2 Players", WS_VISIBLE | WS_CHILD,
            240, 15, 90, 35, hwnd, (HMENU)3, nullptr, nullptr);

        statusText = CreateWindowA("STATIC", "Turn: Player 1", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 310, 25, hwnd, nullptr, nullptr, nullptr);

        bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        CreateWindowA("STATIC", "Letter:", WS_VISIBLE | WS_CHILD,
            20, 95, 60, 25, hwnd, nullptr, nullptr, nullptr);
        letterBox = CreateWindowA("EDIT", "A", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_UPPERCASE | ES_CENTER,
            85, 92, 40, 25, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(letterBox, EM_SETLIMITTEXT, 1, 0);

        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                int id = 100 + r * 3 + c;
                cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 130 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(cells[r][c], WM_SETFONT, (WPARAM)bigFont, TRUE);
            }
        }

        startGame(hwnd, 1);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id >= 1 && id <= 3) startGame(hwnd, id);

        if (id >= 100 && id <= 108) {
            int row = (id - 100) / 3;
            int col = (id - 100) % 3;
            char letter = readLetter();

            if (letter == 0) {
                MessageBoxA(hwnd, "Type a letter (A-Z) in the Letter box first.", "No letter", MB_OK);
                return 0;
            }

            if (game->submit_move(bgf::Move<char>(row, col, letter))) {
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
    wc.lpszClassName = "WordWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("WordWindow", "Word Tic-Tac-Toe",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 500,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0)) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return 0;
}