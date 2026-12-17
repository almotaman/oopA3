#define NOMINMAX
#include <windows.h>

#include <array>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>
#include <vector>

#include "BoardGame_Framework.h"
#include "Diamond_Game.h"
#include "FiveByFiveBoard.h"
#include "FiveByFivePlayer.h"
#include "FourByFour_Game.h"
#include "FourInRow.h"
#include "InfinityBoard.h"
#include "Memory_Game.h"
#include "Misere_Game.h"
#include "NumericalBoard.h"
#include "Pyramid_Game.h"
#include "SUS.h"
#include "WordBoard.h"
#include "WordPlayer.h"
#include "XO_Game.h"

namespace {

enum ControlId {
    ID_GAME_COMBO = 1,
    ID_MODE_COMBO = 2,
    ID_BTN_NEW = 3,
    ID_INPUT_BOX = 4,
    ID_CELL_BASE = 100 // 100..141 for up to 6x7 cells
};

enum GameId {
    GAME_SUS = 0,
    GAME_FOUR_IN_ROW = 1,
    GAME_5X5 = 2,
    GAME_WORD = 3,
    GAME_MISERE = 4,
    GAME_DIAMOND = 5,
    GAME_4X4 = 6,
    GAME_PYRAMID = 7,
    GAME_NUMERICAL = 8,
    GAME_INFINITY = 9,
    GAME_MEMORY = 10,
    GAME_XO = 11
};

enum PlayerMode {
    MODE_VS_AI = 0,
    MODE_VS_RANDOM = 1,
    MODE_2P = 2
};

constexpr int MAX_GRID_ROWS = 6;
constexpr int MAX_GRID_COLS = 7;

HWND g_gameCombo = nullptr;
HWND g_modeCombo = nullptr;
HWND g_btnNew = nullptr;
HWND g_statusText = nullptr;
HWND g_hintText = nullptr;
HWND g_inputLabel = nullptr;
HWND g_inputBox = nullptr;
HWND g_cells[MAX_GRID_ROWS][MAX_GRID_COLS] = {};

HFONT g_uiFont = nullptr;
HFONT g_bigFont = nullptr;
HFONT g_medFont = nullptr;

int g_currentGame = GAME_4X4;
int g_currentMode = MODE_VS_AI;
bool g_isNumerical = false;

// Two-step origin -> target selection state for #7 (4x4 Token-Sliding)
bool g_hasOrigin = false;
int g_originR = -1;
int g_originC = -1;

std::unique_ptr<bgf::GameEngine<char>> g_charEngine;
std::unique_ptr<bgf::GameEngine<int>> g_intEngine;

bool IsCellVisibleInGame(int gameId, int r, int c) {
    switch (gameId) {
    case GAME_FOUR_IN_ROW:
        return r >= 0 && r < 6 && c >= 0 && c < 7;
    case GAME_5X5:
        return r >= 0 && r < 5 && c >= 0 && c < 5;
    case GAME_DIAMOND:
        return DiamondBoard::is_playable_cell(r, c);
    case GAME_4X4:
        return r >= 0 && r < 4 && c >= 0 && c < 4;
    case GAME_PYRAMID:
        return PyramidBoard::is_playable_cell(r, c);
    case GAME_SUS:
    case GAME_WORD:
    case GAME_MISERE:
    case GAME_NUMERICAL:
    case GAME_INFINITY:
    case GAME_MEMORY:
    case GAME_XO:
        return r >= 0 && r < 3 && c >= 0 && c < 3;
    default:
        return false;
    }
}

void LayoutBoardForGame(int gameId) {
    const int boardTop = 145;
    const int areaWidth = 560;

    int rows = 3, cols = 3, cellSize = 105, gap = 8;
    if (gameId == GAME_FOUR_IN_ROW) {
        rows = 6; cols = 7; cellSize = 62; gap = 6;
    } else if (gameId == GAME_5X5 || gameId == GAME_DIAMOND) {
        rows = 5; cols = 5; cellSize = 74; gap = 6;
    } else if (gameId == GAME_4X4) {
        rows = 4; cols = 4; cellSize = 88; gap = 8;
    } else if (gameId == GAME_PYRAMID) {
        rows = 3; cols = 5; cellSize = 84; gap = 8;
    }

    int totalW = cols * cellSize + (cols - 1) * gap;
    int startX = (areaWidth - totalW) / 2;
    HFONT cellFont = (cellSize >= 95) ? g_bigFont : g_medFont;

    for (int r = 0; r < MAX_GRID_ROWS; ++r) {
        for (int c = 0; c < MAX_GRID_COLS; ++c) {
            if (r < rows && c < cols && IsCellVisibleInGame(gameId, r, c)) {
                int x = startX + c * (cellSize + gap);
                int y = boardTop + r * (cellSize + gap);
                MoveWindow(g_cells[r][c], x, y, cellSize, cellSize, TRUE);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)cellFont, TRUE);
                ShowWindow(g_cells[r][c], SW_SHOW);
            } else {
                ShowWindow(g_cells[r][c], SW_HIDE);
            }
        }
    }

    // Show extra input box only for Word (#4) and Numerical (#9)
    if (gameId == GAME_WORD) {
        SetWindowTextA(g_inputLabel, "Letter (A-Z):");
        SetWindowTextA(g_inputBox, "A");
        SendMessageA(g_inputBox, EM_SETLIMITTEXT, 1, 0);
        ShowWindow(g_inputLabel, SW_SHOW);
        ShowWindow(g_inputBox, SW_SHOW);
    } else if (gameId == GAME_NUMERICAL) {
        SetWindowTextA(g_inputLabel, "Number (1-9):");
        SetWindowTextA(g_inputBox, "1");
        SendMessageA(g_inputBox, EM_SETLIMITTEXT, 1, 0);
        ShowWindow(g_inputLabel, SW_SHOW);
        ShowWindow(g_inputBox, SW_SHOW);
    } else {
        ShowWindow(g_inputLabel, SW_HIDE);
        ShowWindow(g_inputBox, SW_HIDE);
    }
}

std::string BuildNumericalHint(const std::vector<std::vector<int>>& mat, int turnSymbol) {
    bool used[10] = {};
    for (const auto& row : mat) {
        for (int v : row) {
            if (v >= 1 && v <= 9) used[v] = true;
        }
    }
    bool wantOdd = (turnSymbol == 1);
    std::string list = wantOdd ? "Odd available: " : "Even available: ";
    bool first = true;
    for (int n = wantOdd ? 1 : 2; n <= 9; n += 2) {
        if (!used[n]) {
            if (!first) list += ", ";
            list += std::to_string(n);
            first = false;
        }
    }
    return list;
}

void UpdateScreen(HWND hwnd, bool showGameOverDialog = true) {
    if (g_isNumerical && g_intEngine) {
        const auto mat = g_intEngine->get_board().get_display_matrix();
        bool isOver = (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                std::string label = (mat[r][c] == 0) ? " " : std::to_string(mat[r][c]);
                SetWindowTextA(g_cells[r][c], label.c_str());
                EnableWindow(g_cells[r][c], !isOver);
            }
        }

        if (isOver) {
            std::string msg = g_intEngine->get_status_message();
            SetWindowTextA(g_statusText, msg.c_str());
            SetWindowTextA(g_hintText, "Game finished. Click Start / Reset to play again.");
            if (showGameOverDialog) MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
        } else {
            const auto& cur = g_intEngine->get_current_player();
            std::string turn = "Turn: " + cur.get_name() + (cur.get_symbol() == 1 ? " (Odd)" : " (Even)");
            SetWindowTextA(g_statusText, turn.c_str());
            SetWindowTextA(g_hintText, BuildNumericalHint(mat, cur.get_symbol()).c_str());
        }
        return;
    }

    if (!g_charEngine) return;

    const auto mat = g_charEngine->get_board().get_display_matrix();
    bool isOver = (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < MAX_GRID_ROWS; ++r) {
        for (int c = 0; c < MAX_GRID_COLS; ++c) {
            if (!IsCellVisibleInGame(g_currentGame, r, c)) continue;
            char ch = mat[r][c];
            std::string label;
            if (g_currentGame == GAME_4X4 && g_hasOrigin && r == g_originR && c == g_originC) {
                label = std::string("[") + ch + "]";
            } else {
                label = (ch == '\0' || ch == '#') ? " " : std::string(1, ch);
            }
            SetWindowTextA(g_cells[r][c], label.c_str());
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    std::string extraInfo;
    if (g_currentGame == GAME_5X5) {
        extraInfo = "  |  3-in-a-row: X=" + std::to_string(FiveByFiveBoard::countThrees(mat, 'X')) +
                    " O=" + std::to_string(FiveByFiveBoard::countThrees(mat, 'O'));
    } else if (g_currentGame == GAME_SUS) {
        const auto* sb = dynamic_cast<const SUS_Board*>(&g_charEngine->get_board());
        if (sb) {
            extraInfo = "  |  Score S=" + std::to_string(sb->get_score('S')) +
                        " U=" + std::to_string(sb->get_score('U'));
        }
    }

    if (isOver) {
        std::string msg = g_charEngine->get_status_message() + extraInfo;
        SetWindowTextA(g_statusText, msg.c_str());
        SetWindowTextA(g_hintText, "Game finished. Click Start / Reset to play again.");
        if (showGameOverDialog) MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        const auto& cur = g_charEngine->get_current_player();
        std::string status = "Turn: " + cur.get_name();
        if (g_currentGame != GAME_WORD) {
            status += std::string(" (") + cur.get_symbol() + ")";
        }
        status += extraInfo;
        SetWindowTextA(g_statusText, status.c_str());

        if (g_currentGame == GAME_SUS) {
            SetWindowTextA(g_hintText, "SUS (3x3): Player 1 places 'S', Player 2 places 'U'. Most S-U-S wins.");
        } else if (g_currentGame == GAME_FOUR_IN_ROW) {
            SetWindowTextA(g_hintText, "Four-in-a-Row (6x7): click any square in a column to drop your piece.");
        } else if (g_currentGame == GAME_4X4) {
            if (g_hasOrigin) {
                std::string sel = "Selected token at (" + std::to_string(g_originR) + "," +
                                  std::to_string(g_originC) + ") - click an adjacent empty square.";
                SetWindowTextA(g_hintText, sel.c_str());
            } else {
                SetWindowTextA(g_hintText, "Step 1: Click one of your tokens. Step 2: Click adjacent empty cell.");
            }
        } else if (g_currentGame == GAME_PYRAMID) {
            SetWindowTextA(g_hintText, "Pyramid 1+3+5 grid: align 3 horizontally, vertically, or diagonally.");
        } else if (g_currentGame == GAME_DIAMOND) {
            SetWindowTextA(g_hintText, "Diamond 5x5: simultaneously complete a line of 3 AND a line of 4.");
        } else if (g_currentGame == GAME_MISERE) {
            SetWindowTextA(g_hintText, "Misere rule: making 3 in a row LOSES! Force your opponent to make 3.");
        } else if (g_currentGame == GAME_WORD) {
            SetWindowTextA(g_hintText, "Type a letter A-Z above, then click a cell to form a 3-letter word.");
        } else if (g_currentGame == GAME_INFINITY) {
            SetWindowTextA(g_hintText, "Infinity 3x3: after 6 moves, the oldest mark vanishes each turn.");
        } else if (g_currentGame == GAME_MEMORY) {
            SetWindowTextA(g_hintText, "Memory 3x3: placed marks are hidden ('?') - remember every move!");
        } else if (g_currentGame == GAME_5X5) {
            SetWindowTextA(g_hintText, "5x5 Tic-Tac-Toe: most 3-in-a-row sequences after 24 moves wins.");
        } else {
            SetWindowTextA(g_hintText, "Classic 3x3 X-O: align 3 in a row to win.");
        }
    }
}

void StartSelectedGame(HWND hwnd) {
    g_currentGame = static_cast<int>(SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0));
    g_currentMode = static_cast<int>(SendMessageA(g_modeCombo, CB_GETCURSEL, 0, 0));
    if (g_currentGame < 0) g_currentGame = GAME_4X4;
    if (g_currentMode < 0) g_currentMode = MODE_VS_AI;

    g_hasOrigin = false;
    g_originR = -1;
    g_originC = -1;
    g_charEngine.reset();
    g_intEngine.reset();
    g_isNumerical = (g_currentGame == GAME_NUMERICAL);

    LayoutBoardForGame(g_currentGame);

    if (g_isNumerical) {
        auto board = std::make_shared<NumericalBoard>();
        auto p1 = std::make_shared<bgf::Player<int>>("Player 1", 1, bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<int>> p2;
        if (g_currentMode == MODE_2P) {
            p2 = std::make_shared<bgf::Player<int>>("Player 2", 2, bgf::PlayerType::HUMAN);
        } else {
            p2 = std::make_shared<bgf::RandomPlayer<int>>("Random Bot", 2);
        }
        g_intEngine = std::make_unique<bgf::GameEngine<int>>(
            board, std::array<std::shared_ptr<bgf::Player<int>>, 2>{ p1, p2 }, nullptr);
        UpdateScreen(hwnd, false);
        return;
    }

    std::shared_ptr<bgf::Board<char>> board;
    auto p1 = std::make_shared<bgf::Player<char>>("Player 1", 'X', bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<char>> p2;

    if (g_currentGame == GAME_WORD) {
        p1 = std::make_shared<bgf::Player<char>>("Player 1", '1', bgf::PlayerType::HUMAN);
    } else if (g_currentGame == GAME_SUS) {
        p1 = std::make_shared<bgf::Player<char>>("Player 1", 'S', bgf::PlayerType::HUMAN);
    }

    switch (g_currentGame) {
    case GAME_SUS:
        board = std::make_shared<SUS_Board>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<SUS_AIPlayer>("Smart AI", 'U');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'U');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'U', bgf::PlayerType::HUMAN);
        break;

    case GAME_FOUR_IN_ROW:
        board = std::make_shared<FourInRow_Board>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<FourInRow_AIPlayer>("Smart AI", 'O');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;

    case GAME_5X5:
        board = std::make_shared<FiveByFiveBoard>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<FiveByFiveSmartPlayer>("Smart AI", 'O');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;

    case GAME_WORD:
        board = std::make_shared<WordBoard>();
        if (!WordBoard::dictionaryLoaded()) {
            MessageBoxA(hwnd, "dic.txt was not found! Place dic.txt next to the executable.", "Missing Dictionary", MB_ICONWARNING | MB_OK);
        }
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<WordSmartPlayer>("Smart AI", '2');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<WordRandomPlayer>("Random Bot", '2');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", '2', bgf::PlayerType::HUMAN);
        break;

    case GAME_MISERE:
        board = std::make_shared<MisereBoard>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<MisereSmartPlayer>("Smart AI", 'O');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;

    case GAME_DIAMOND:
        board = std::make_shared<DiamondBoard>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<DiamondSmartPlayer>("Smart AI", 'O');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;

    case GAME_4X4:
        board = std::make_shared<FourByFourBoard>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<FourByFourSmartPlayer>("Smart AI", 'O');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;

    case GAME_PYRAMID:
        board = std::make_shared<PyramidBoard>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<PyramidSmartPlayer>("Smart AI", 'O');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;

    case GAME_INFINITY:
        board = std::make_shared<InfinityBoard>();
        if (g_currentMode == MODE_2P) p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        else p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        break;

    case GAME_MEMORY:
        board = std::make_shared<MemoryBoard>();
        if (g_currentMode == MODE_2P) p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        else p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        break;

    case GAME_XO:
    default:
        board = std::make_shared<XOBoard>();
        if (g_currentMode == MODE_VS_AI) p2 = std::make_shared<XOMinimaxPlayer>("Smart AI", 'O');
        else if (g_currentMode == MODE_VS_RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
        else p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;
    }

    g_charEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateScreen(hwnd, false);
}

void HandleCellClick(HWND hwnd, int r, int c) {
    if (g_isNumerical) {
        if (!g_intEngine || g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;

        char buf[8] = {};
        GetWindowTextA(g_inputBox, buf, sizeof(buf));
        if (!std::isdigit(static_cast<unsigned char>(buf[0])) || buf[0] == '0') {
            MessageBoxA(hwnd, "Enter a digit 1-9 in the Number box first.", "Invalid Number", MB_OK);
            return;
        }
        int val = buf[0] - '0';
        if (g_intEngine->submit_move(bgf::Move<int>(r, c, val))) {
            UpdateScreen(hwnd, true);
            if (g_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
                g_intEngine->step_ai();
                UpdateScreen(hwnd, true);
            }
        } else {
            SetWindowTextA(g_hintText, "Invalid move: check cell is empty, parity matches, and number is unused.");
        }
        return;
    }

    if (!g_charEngine || g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;

    char sym = g_charEngine->get_current_player().get_symbol();

    // Two-step origin-to-target click handling for #7 (4x4 Token-Sliding Tic-Tac-Toe)
    if (g_currentGame == GAME_4X4) {
        const auto& mat = g_charEngine->get_board().get_board_matrix();
        if (!g_hasOrigin) {
            if (mat[r][c] == sym) {
                g_hasOrigin = true;
                g_originR = r;
                g_originC = c;
                UpdateScreen(hwnd, false);
            } else {
                SetWindowTextA(g_hintText, "Step 1: Click one of YOUR tokens to slide.");
            }
            return;
        }

        if (r == g_originR && c == g_originC) {
            g_hasOrigin = false;
            UpdateScreen(hwnd, false);
            return;
        }
        if (mat[r][c] == sym) {
            g_originR = r;
            g_originC = c;
            UpdateScreen(hwnd, false);
            return;
        }

        bgf::Move<char> slide(r, c, sym, g_originR, g_originC);
        if (g_charEngine->submit_move(slide)) {
            g_hasOrigin = false;
            UpdateScreen(hwnd, true);
            if (g_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
                g_charEngine->step_ai();
                UpdateScreen(hwnd, true);
            }
        } else {
            SetWindowTextA(g_hintText, "Invalid slide! Target must be horizontally or vertically adjacent and empty.");
        }
        return;
    }

    char moveSym = sym;
    if (g_currentGame == GAME_WORD) {
        char buf[8] = {};
        GetWindowTextA(g_inputBox, buf, sizeof(buf));
        if (!std::isalpha(static_cast<unsigned char>(buf[0]))) {
            MessageBoxA(hwnd, "Type a letter (A-Z) in the Letter box first.", "No Letter", MB_OK);
            return;
        }
        moveSym = static_cast<char>(std::toupper(static_cast<unsigned char>(buf[0])));
    }

    if (g_charEngine->submit_move(bgf::Move<char>(r, c, moveSym))) {
        UpdateScreen(hwnd, true);
        if (g_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
            g_charEngine->step_ai();
            UpdateScreen(hwnd, true);
        }
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_uiFont = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_medFont = CreateFontA(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_bigFont = CreateFontA(44, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_gameCombo = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            18, 14, 235, 280, hwnd, (HMENU)ID_GAME_COMBO, nullptr, nullptr);
        SendMessageA(g_gameCombo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        const char* gameNames[] = {
            "#1  SUS Tic-Tac-Toe",
            "#2  Four-in-a-Row (6x7)",
            "#3  5x5 Tic-Tac-Toe",
            "#4  Word Tic-Tac-Toe",
            "#5  Misere Tic-Tac-Toe",
            "#6  Diamond Tic-Tac-Toe",
            "#7  4x4 Tic-Tac-Toe (Sliding)",
            "#8  Pyramid Tic-Tac-Toe",
            "#9  Numerical Tic-Tac-Toe",
            "#11 Infinity Tic-Tac-Toe",
            "#13 Memory Tic-Tac-Toe",
            "XO  Classic Tic-Tac-Toe"
        };
        for (const char* name : gameNames) {
            SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)name);
        }
        SendMessageA(g_gameCombo, CB_SETCURSEL, GAME_4X4, 0);

        g_modeCombo = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            265, 14, 165, 150, hwnd, (HMENU)ID_MODE_COMBO, nullptr, nullptr);
        SendMessageA(g_modeCombo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0, (LPARAM)"Human vs Smart AI");
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0, (LPARAM)"Human vs Random");
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0, (LPARAM)"2 Players");
        SendMessageA(g_modeCombo, CB_SETCURSEL, MODE_VS_AI, 0);

        g_btnNew = CreateWindowA("BUTTON", "Start / Reset", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            442, 13, 100, 28, hwnd, (HMENU)ID_BTN_NEW, nullptr, nullptr);
        SendMessageA(g_btnNew, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 50, 530, 22, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_hintText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 76, 530, 22, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_hintText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_inputLabel = CreateWindowA("STATIC", "Letter (A-Z):", WS_CHILD | SS_RIGHT,
            170, 108, 110, 22, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_inputLabel, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_inputBox = CreateWindowA("EDIT", "A", WS_CHILD | WS_BORDER | ES_UPPERCASE | ES_CENTER,
            288, 105, 45, 26, hwnd, (HMENU)ID_INPUT_BOX, nullptr, nullptr);
        SendMessageA(g_inputBox, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        for (int r = 0; r < MAX_GRID_ROWS; ++r) {
            for (int c = 0; c < MAX_GRID_COLS; ++c) {
                int id = ID_CELL_BASE + (r * MAX_GRID_COLS + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_CHILD | BS_PUSHBUTTON,
                    0, 0, 60, 60, hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
            }
        }

        StartSelectedGame(hwnd);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == ID_BTN_NEW ||
            ((id == ID_GAME_COMBO || id == ID_MODE_COMBO) && code == CBN_SELCHANGE)) {
            StartSelectedGame(hwnd);
            return 0;
        }

        if (id >= ID_CELL_BASE && id < ID_CELL_BASE + MAX_GRID_ROWS * MAX_GRID_COLS) {
            int idx = id - ID_CELL_BASE;
            HandleCellClick(hwnd, idx / MAX_GRID_COLS, idx % MAX_GRID_COLS);
            return 0;
        }
    }

    if (msg == WM_DESTROY) {
        if (g_uiFont) DeleteObject(g_uiFont);
        if (g_medFont) DeleteObject(g_medFont);
        if (g_bigFont) DeleteObject(g_bigFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("FCAIBoardGamesWindow", "FCAI Board Games Suite (Win32 GUI)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 576, 615,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
