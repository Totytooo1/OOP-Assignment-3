#include "GameSession.h"
#include "Diamond.h"
#include "Fourbyfour.h"
#include "FourInRow.h"
#include "Game13.h"
#include "Game3.h"
#include "Game4.h"
#include "Game8.h"
#include "Infinity_Game.h"
#include "Misere.h"
#include "SUS.h"
#include "numerical.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <windowsx.h>

namespace {

    // ==================================================================
    //                         CONTROL IDS & COLORS
    // ==================================================================

    constexpr int ID_GAME_BOX = 101;
    constexpr int ID_BTN_NEWGAME = 102;
    constexpr int ID_NAME1_EDIT = 103;
    constexpr int ID_TYPE1_BOX = 104;
    constexpr int ID_NAME2_EDIT = 105;
    constexpr int ID_TYPE2_BOX = 106;
    constexpr int ID_BTN_EXIT = 107;
    constexpr int ID_POPUP_EDIT = 201;

    constexpr UINT_PTR TIMER_AI = 1;

    constexpr COLORREF CLR_BG = RGB(0x0f, 0x14, 0x22);
    constexpr COLORREF CLR_CARD = RGB(0x16, 0x1d, 0x2e);
    constexpr COLORREF CLR_INPUT_BG = RGB(0x1e, 0x29, 0x3b);
    constexpr COLORREF CLR_CELL_BG = RGB(0x1e, 0x29, 0x3b);
    constexpr COLORREF CLR_CELL_HOVER = RGB(0x27, 0x34, 0x49);
    constexpr COLORREF CLR_CELL_SEL = RGB(0x63, 0x66, 0xf1);
    constexpr COLORREF CLR_BORDER = RGB(0x33, 0x41, 0x55);
    constexpr COLORREF CLR_ACCENT = RGB(0x63, 0x66, 0xf1);
    constexpr COLORREF CLR_PURPLE = RGB(0x8b, 0x5c, 0xf6);
    constexpr COLORREF CLR_PURPLE_LIT = RGB(0xa7, 0x8b, 0xfa);
    constexpr COLORREF CLR_BTN_NEW = RGB(0x7c, 0x5d, 0xfa);
    constexpr COLORREF CLR_BTN_NEW_DN = RGB(0x5b, 0x3e, 0xe0);
    constexpr COLORREF CLR_BTN_EXIT = RGB(0xef, 0x44, 0x44);
    constexpr COLORREF CLR_BTN_EX_DN = RGB(0xdc, 0x26, 0x26);
    constexpr COLORREF CLR_BTN_MUTED = RGB(0x33, 0x41, 0x55);
    constexpr COLORREF CLR_BTN_MUT_DN = RGB(0x47, 0x55, 0x69);
    constexpr COLORREF CLR_INDIGO = RGB(0x81, 0x8c, 0xf8);
    constexpr COLORREF CLR_PINK = RGB(0xf4, 0x72, 0xb6);
    constexpr COLORREF CLR_TEXT = RGB(0xe2, 0xe8, 0xf0);
    constexpr COLORREF CLR_TEXT_MUTED = RGB(0x94, 0xa3, 0xb8);
    constexpr COLORREF CLR_RULES_TEXT = RGB(0xcb, 0xd5, 0xe1);
    constexpr COLORREF CLR_ERROR_TEXT = RGB(0xfd, 0xa4, 0xaf);
    constexpr COLORREF CLR_GLOW = RGB(0x2e, 0x26, 0x6d);

    // ==================================================================
    //                         GAME CATALOG
    // ==================================================================

    struct PlayerConfig {
        std::string name;
        bgf::PlayerType type;
    };

    using SessionFactory = std::function<std::unique_ptr<GameSession>(
        const PlayerConfig&,
        const PlayerConfig&
    )>;

    struct GameInfo {
        std::string title;
        std::string rules;
        bool hasAI;
        bool needsDictionary;
        SessionFactory create;
    };

    template <typename T, typename AI>
    std::shared_ptr<bgf::Player<T>> makePlayer(const PlayerConfig& cfg, T symbol) {
        switch (cfg.type) {
        case bgf::PlayerType::AI:
            return std::make_shared<AI>(cfg.name, symbol);
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<T>>(cfg.name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<T>>(cfg.name, symbol, bgf::PlayerType::HUMAN);
        }
    }

    template <typename T, typename BoardType, typename AI>
    std::unique_ptr<GameSession> makeSession(
        const PlayerConfig& p1,
        const PlayerConfig& p2,
        T symbol1,
        T symbol2,
        InputKind kind,
        T blank,
        std::function<bool(int, int)> blocked = nullptr
    ) {
        std::shared_ptr<bgf::Board<T>> board = std::make_shared<BoardType>();
        std::array<std::shared_ptr<bgf::Player<T>>, 2> players = {
            makePlayer<T, AI>(p1, symbol1),
            makePlayer<T, AI>(p2, symbol2)
        };
        return std::make_unique<EngineSession<T>>(board, players, kind, blank, std::move(blocked));
    }

    const std::vector<GameInfo>& games() {
        static const std::vector<GameInfo> list = {
            {
                "Numerical Tic-Tac-Toe",
                "Player 1 plays odd numbers, Player 2 plays even numbers. Each number once. Make a line that sums to 15.",
                false, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<int, NumericalBoard, bgf::RandomPlayer<int>>(
                        a, b, 1, 2, InputKind::ChosenNumber, 0);
                }
            },
            {
                "Memory Tic-Tac-Toe",
                "Moves are hidden after they are played. Remember where everything is!",
                false, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, Game13Board, bgf::RandomPlayer<char>>(
                        a, b, 'X', 'O', InputKind::PlayerSymbol, ' ');
                }
            },
            {
                "SUS",
                "Player 1 places S, Player 2 places U. Score by forming S-U-S.",
                false, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, SUSBoard, bgf::RandomPlayer<char>>(
                        a, b, 'S', 'U', InputKind::PlayerSymbol, ' ');
                }
            },
            {
                "Four in a Row",
                "Click a column: the piece drops to the lowest free cell. Connect four to win.",
                false, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, FourInRowBoard, bgf::RandomPlayer<char>>(
                        a, b, 'x', 'o', InputKind::PlayerSymbol, ' ');
                }
            },
            {
                "Infinity Tic-Tac-Toe",
                "Old marks disappear as new ones are placed. Get three in a row.",
                false, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, InfinityBoard, bgf::RandomPlayer<char>>(
                        a, b, 'X', 'O', InputKind::PlayerSymbol, ' ');
                }
            },
            {
                "5x5 Tic-Tac-Toe",
                "Whoever makes the most three-in-a-rows wins.",
                true, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, Game3Board, Game3AIPlayer>(
                        a, b, 'X', 'O', InputKind::PlayerSymbol, ' ');
                }
            },
            {
                "Word Tic-Tac-Toe",
                "Click a cell, then enter a letter. Form a valid 3-letter word to win.",
                true, true,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, Game4Board, Game4AIPlayer>(
                        a, b, 'X', 'O', InputKind::ChosenLetter, ' ');
                }
            },
            {
                "Pyramid Tic-Tac-Toe",
                "Play on the pyramid board. Get three in a row.",
                true, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, Game8Board, Game8AIPlayer>(
                        a, b, 'X', 'O', InputKind::PlayerSymbol, ' ',
                        [](int r, int c) { return std::abs(c - 2) > r; });
                }
            },
            {
                "Diamond Tic-Tac-Toe",
                "Make a line of 3 AND a line of 4 (in different directions) to win.",
                true, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, DiamondBoard, DiamondMinimaxPlayer>(
                        a, b, 'X', 'O', InputKind::PlayerSymbol, '.',
                        [](int r, int c) { return !DiamondBoard::in_diamond(r, c); });
                }
            },
            {
                "4x4 Tic-Tac-Toe",
                "Select one of your pieces, then click an adjacent empty cell. Get three in a row.",
                true, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, FourByFourBoard, FourByFourMinimaxPlayer>(
                        a, b, 'X', 'O', InputKind::MovePiece, ' ');
                }
            },
            {
                "Misere Tic-Tac-Toe",
                "Whoever makes three in a row LOSES.",
                true, false,
                [](const PlayerConfig& a, const PlayerConfig& b) {
                    return makeSession<char, MisereBoard, MisereMinimaxPlayer>(
                        a, b, 'X', 'O', InputKind::PlayerSymbol, ' ');
                }
            }
        };
        return list;
    }

    // ==================================================================
    //                         HELPERS
    // ==================================================================

    std::string trim(const std::string& s) {
        size_t start = 0;
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
            ++start;
        }
        size_t end = s.size();
        while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
            --end;
        }
        return s.substr(start, end - start);
    }

    std::string getWindowTextStd(HWND h) {
        int len = GetWindowTextLengthA(h);
        if (len <= 0) return "";
        std::string buf(static_cast<size_t>(len) + 1, '\0');
        GetWindowTextA(h, &buf[0], len + 1);
        buf.resize(static_cast<size_t>(len));
        return buf;
    }

    void drawRoundRect(HDC hdc, const RECT& r, int radius, COLORREF fill, COLORREF border, int borderW = 1) {
        HBRUSH br = CreateSolidBrush(fill);
        HPEN pen = (borderW > 0) ? CreatePen(PS_SOLID, borderW, border) : CreatePen(PS_NULL, 0, fill);
        HGDIOBJ oldBr = SelectObject(hdc, br);
        HGDIOBJ oldPen = SelectObject(hdc, pen);
        RoundRect(hdc, r.left, r.top, r.right, r.bottom, radius, radius);
        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldPen);
        DeleteObject(br);
        DeleteObject(pen);
    }

    void fillSolid(HDC hdc, const RECT& r, COLORREF color) {
        HBRUSH br = CreateSolidBrush(color);
        FillRect(hdc, &r, br);
        DeleteObject(br);
    }

    HFONT makeFont(int pxHeight, int weight, const char* family = "Segoe UI") {
        return CreateFontA(
            -pxHeight, 0, 0, 0, weight,
            FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, family
        );
    }

    // ==================================================================
    //                         APPLICATION STATE
    // ==================================================================

    struct AppState {
        HINSTANCE hInst = nullptr;
        HWND gameBox = nullptr;
        HWND newGameBtn = nullptr;
        HWND name1Edit = nullptr;
        HWND type1Box = nullptr;
        HWND name2Edit = nullptr;
        HWND type2Box = nullptr;
        HWND exitBtn = nullptr;

        // Fonts & brushes
        HFONT fontTitle = nullptr;
        HFONT fontSubtitle = nullptr;
        HFONT fontCaption = nullptr;
        HFONT fontBody = nullptr;
        HFONT fontBold = nullptr;
        HFONT fontInput = nullptr;
        HFONT fontCell = nullptr;
        int fontCellSize = 0;

        HBRUSH brushBg = nullptr;
        HBRUSH brushCard = nullptr;
        HBRUSH brushInput = nullptr;

        // Layout rects
        int clientW = 1120;
        int clientH = 760;
        RECT cardRect{};
        RECT gameCaptionRect{};
        RECT rulesRect{};
        RECT p1CaptionRect{};
        RECT p2CaptionRect{};
        RECT name1BoxRect{};
        RECT name2BoxRect{};
        int bannerY = 10;
        int bannerH = 54;
        int subtitleY = 64;
        int statusTop = 260;
        int statusH = 34;

        // Board geometry
        int boardX = 0;
        int boardY = 0;
        int cellSize = 90;
        int cellGap = 8;

        // Interaction state
        int hoverRow = -1;
        int hoverCol = -1;
        bool trackingLeave = false;
        int selectedRow = -1;
        int selectedCol = -1;

        // Game state
        std::unique_ptr<GameSession> session;
        std::string rulesText;
        std::string statusText;
        bool statusIsError = false;
    };

    // ==================================================================
    //                         MODAL INPUT POPUP
    // ==================================================================

    struct PopupState {
        bool isLetter = true;
        bool accepted = false;
        bool done = false;
        int value = 0;
        std::string errorMsg;

        HWND edit = nullptr;
        HWND okBtn = nullptr;
        HWND cancelBtn = nullptr;

        HFONT fontBody = nullptr;
        HFONT fontBold = nullptr;
        HFONT fontInput = nullptr;
        HBRUSH brushInput = nullptr;
        RECT editBoxRect{ 130, 62, 250, 102 };
    };

    LRESULT CALLBACK InputDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        PopupState* ps = reinterpret_cast<PopupState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));

        switch (msg) {
        case WM_NCCREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTA*>(lParam);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return DefWindowProcA(hwnd, msg, wParam, lParam);
        }

        case WM_CREATE: {
            if (!ps) return -1;
            ps->edit = CreateWindowExA(
                0, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_CENTER |
                (ps->isLetter ? ES_UPPERCASE : ES_NUMBER),
                ps->editBoxRect.left + 8, ps->editBoxRect.top + 9,
                (ps->editBoxRect.right - ps->editBoxRect.left) - 16, 22,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_POPUP_EDIT)),
                GetModuleHandleA(nullptr), nullptr
            );
            SendMessageA(ps->edit, WM_SETFONT, reinterpret_cast<WPARAM>(ps->fontInput), TRUE);
            SendMessageA(ps->edit, EM_SETLIMITTEXT, 1, 0);

            ps->okBtn = CreateWindowExA(
                0, "BUTTON", "OK",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                92, 134, 90, 32,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDOK)),
                GetModuleHandleA(nullptr), nullptr
            );
            ps->cancelBtn = CreateWindowExA(
                0, "BUTTON", "Cancel",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                198, 134, 90, 32,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDCANCEL)),
                GetModuleHandleA(nullptr), nullptr
            );
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_CTLCOLOREDIT: {
            if (!ps) break;
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, CLR_TEXT);
            SetBkColor(hdc, CLR_INPUT_BG);
            return reinterpret_cast<LRESULT>(ps->brushInput);
        }

        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
            if (!ps || !dis) break;
            bool isOk = (dis->CtlID == IDOK);
            bool pressed = (dis->itemState & ODS_SELECTED) != 0;
            fillSolid(dis->hDC, dis->rcItem, CLR_CARD);
            COLORREF bg = isOk ? (pressed ? CLR_BTN_NEW_DN : CLR_BTN_NEW)
                : (pressed ? CLR_BTN_MUT_DN : CLR_BTN_MUTED);
            drawRoundRect(dis->hDC, dis->rcItem, 8, bg, bg, 0);
            SetBkMode(dis->hDC, TRANSPARENT);
            SetTextColor(dis->hDC, RGB(255, 255, 255));
            HGDIOBJ oldF = SelectObject(dis->hDC, ps->fontBold);
            RECT rc = dis->rcItem;
            DrawTextA(dis->hDC, isOk ? "OK" : "Cancel", -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(dis->hDC, oldF);
            return TRUE;
        }

        case WM_PAINT: {
            if (!ps) break;
            PAINTSTRUCT pstruct;
            HDC hdc = BeginPaint(hwnd, &pstruct);
            RECT rc{};
            GetClientRect(hwnd, &rc);
            fillSolid(hdc, rc, CLR_CARD);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, CLR_TEXT);
            HGDIOBJ oldF = SelectObject(hdc, ps->fontBody);
            RECT promptRc{ 20, 18, rc.right - 20, 56 };
            const char* prompt = ps->isLetter
                ? "Enter a letter (A-Z):"
                : "Pick a number from 1 to 9\n(Player 1: odd, Player 2: even)";
            DrawTextA(hdc, prompt, -1, &promptRc, DT_CENTER | DT_VCENTER | DT_WORDBREAK);

            drawRoundRect(hdc, ps->editBoxRect, 8, CLR_INPUT_BG, CLR_ACCENT, 2);

            if (!ps->errorMsg.empty()) {
                SetTextColor(hdc, CLR_ERROR_TEXT);
                RECT errRc{ 16, 108, rc.right - 16, 128 };
                DrawTextA(hdc, ps->errorMsg.c_str(), -1, &errRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            SelectObject(hdc, oldF);
            EndPaint(hwnd, &pstruct);
            return 0;
        }

        case WM_COMMAND: {
            if (!ps) break;
            int id = LOWORD(wParam);
            if (id == IDOK) {
                std::string txt = trim(getWindowTextStd(ps->edit));
                if (ps->isLetter) {
                    char ch = (txt.size() == 1)
                        ? static_cast<char>(std::toupper(static_cast<unsigned char>(txt[0])))
                        : '\0';
                    if (ch < 'A' || ch > 'Z') {
                        ps->errorMsg = "Please enter a single letter (A-Z).";
                        InvalidateRect(hwnd, nullptr, FALSE);
                        SetFocus(ps->edit);
                        return 0;
                    }
                    ps->value = ch;
                }
                else {
                    char ch = (txt.size() == 1) ? txt[0] : '\0';
                    if (ch < '1' || ch > '9') {
                        ps->errorMsg = "Please enter a digit from 1 to 9.";
                        InvalidateRect(hwnd, nullptr, FALSE);
                        SetFocus(ps->edit);
                        return 0;
                    }
                    ps->value = ch - '0';
                }
                ps->accepted = true;
                ps->done = true;
                return 0;
            }
            if (id == IDCANCEL) {
                ps->accepted = false;
                ps->done = true;
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            if (ps) {
                ps->accepted = false;
                ps->done = true;
            }
            return 0;
        }
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

    bool askForValue(HWND owner, AppState* st, bool isLetter, int& outValue) {
        PopupState ps;
        ps.isLetter = isLetter;
        ps.fontBody = st->fontBody;
        ps.fontBold = st->fontBold;
        ps.fontInput = st->fontInput;
        ps.brushInput = st->brushInput;

        const int dlgW = 396;
        const int dlgH = 216;
        RECT ownerRc{};
        GetWindowRect(owner, &ownerRc);
        int x = ownerRc.left + ((ownerRc.right - ownerRc.left) - dlgW) / 2;
        int y = ownerRc.top + ((ownerRc.bottom - ownerRc.top) - dlgH) / 2;

        HWND popup = CreateWindowExA(
            WS_EX_DLGMODALFRAME,
            "BoardGamesInputPopupClass",
            isLetter ? "Choose a letter" : "Choose a number",
            WS_POPUP | WS_CAPTION | WS_SYSMENU,
            x, y, dlgW, dlgH,
            owner, nullptr, st->hInst, &ps
        );
        if (!popup) return false;

        EnableWindow(owner, FALSE);
        ShowWindow(popup, SW_SHOW);
        UpdateWindow(popup);
        SetFocus(ps.edit);

        MSG msg{};
        while (!ps.done && GetMessageA(&msg, nullptr, 0, 0) > 0) {
            if (msg.message == WM_KEYDOWN && msg.hwnd &&
                (msg.hwnd == popup || IsChild(popup, msg.hwnd))) {
                if (msg.wParam == VK_RETURN) {
                    SendMessageA(popup, WM_COMMAND, MAKEWPARAM(IDOK, BN_CLICKED), 0);
                    continue;
                }
                if (msg.wParam == VK_ESCAPE) {
                    SendMessageA(popup, WM_COMMAND, MAKEWPARAM(IDCANCEL, BN_CLICKED), 0);
                    continue;
                }
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
            if (msg.message == WM_QUIT) {
                PostQuitMessage(static_cast<int>(msg.wParam));
                ps.done = true;
            }
        }

        EnableWindow(owner, TRUE);
        DestroyWindow(popup);
        SetActiveWindow(owner);
        SetFocus(owner);

        if (ps.accepted) {
            outValue = ps.value;
            return true;
        }
        return false;
    }

    // ==================================================================
    //                         BOARD LOGIC HELPERS
    // ==================================================================

    void updateCellFont(AppState* st) {
        int targetPx = std::max(12, static_cast<int>(st->cellSize * 0.48));
        if (st->fontCell && st->fontCellSize == targetPx) return;
        if (st->fontCell) DeleteObject(st->fontCell);
        st->fontCell = makeFont(targetPx, FW_BOLD);
        st->fontCellSize = targetPx;
    }

    void updateBoardGeometry(AppState* st) {
        if (!st->session) return;
        int rows = st->session->rows();
        int cols = st->session->columns();
        if (rows <= 0 || cols <= 0) return;

        int marginX = 36;
        int boardTop = st->statusTop + st->statusH + 14;
        int boardBottom = st->clientH - 58;
        int availW = std::max(100, st->clientW - 2 * marginX);
        int availH = std::max(100, boardBottom - boardTop);

        int byW = (availW - st->cellGap * (cols - 1)) / cols;
        int byH = (availH - st->cellGap * (rows - 1)) / rows;
        st->cellSize = std::clamp(std::min(byW, byH), 24, 140);

        int totalW = cols * st->cellSize + (cols - 1) * st->cellGap;
        int totalH = rows * st->cellSize + (rows - 1) * st->cellGap;

        st->boardX = (st->clientW - totalW) / 2;
        st->boardY = boardTop + std::max(0, (availH - totalH) / 2);

        updateCellFont(st);
    }

    void layoutControls(HWND hwnd, AppState* st) {
        if (!st->gameBox) return;

        RECT rc{};
        GetClientRect(hwnd, &rc);
        st->clientW = std::max(1L, rc.right - rc.left);
        st->clientH = std::max(1L, rc.bottom - rc.top);

        const int marginX = 36;
        st->bannerY = 10;
        st->bannerH = 54;
        st->subtitleY = 64;

        const int cardTop = 88;
        const int padX = 22;
        const int padY = 12;
        const int cardW = st->clientW - 2 * marginX;
        const int innerX = marginX + padX;
        const int innerW = cardW - 2 * padX;

        // Row 1: GAME + ComboBox + New Game button
        st->gameCaptionRect = { innerX, cardTop + padY, innerX + 120, cardTop + padY + 15 };
        const int newBtnW = 118;
        const int row1Y = cardTop + padY + 17;
        const int comboW = std::max(140, innerW - newBtnW - 14);
        MoveWindow(st->gameBox, innerX, row1Y, comboW, 280, TRUE);
        MoveWindow(st->newGameBtn, innerX + innerW - newBtnW, row1Y, newBtnW, 30, TRUE);

        // Row 2: Rules text
        st->rulesRect = { innerX, row1Y + 38, innerX + innerW, row1Y + 70 };

        // Row 3: Player 1 & Player 2
        const int colGap = 24;
        const int colW = (innerW - colGap) / 2;
        const int pCapY = row1Y + 74;
        const int pInputY = pCapY + 17;
        const int typeW = 152;
        const int nameW = std::max(80, colW - typeW - 8);
        const int editH = 30;

        st->p1CaptionRect = { innerX, pCapY, innerX + colW, pCapY + 15 };
        st->name1BoxRect = { innerX, pInputY, innerX + nameW, pInputY + editH };
        MoveWindow(st->name1Edit, innerX + 10, pInputY + 6, std::max(40, nameW - 20), 18, TRUE);
        MoveWindow(st->type1Box, innerX + nameW + 8, pInputY, typeW, 180, TRUE);

        const int col2X = innerX + colW + colGap;
        st->p2CaptionRect = { col2X, pCapY, col2X + colW, pCapY + 15 };
        st->name2BoxRect = { col2X, pInputY, col2X + nameW, pInputY + editH };
        MoveWindow(st->name2Edit, col2X + 10, pInputY + 6, std::max(40, nameW - 20), 18, TRUE);
        MoveWindow(st->type2Box, col2X + nameW + 8, pInputY, typeW, 180, TRUE);

        const int cardBottom = pInputY + editH + padY;
        st->cardRect = { marginX, cardTop, marginX + cardW, cardBottom };

        st->statusTop = cardBottom + 12;
        st->statusH = 34;

        // Exit button bottom-right
        const int exitW = 84;
        const int exitH = 34;
        MoveWindow(st->exitBtn, st->clientW - marginX - exitW, st->clientH - 14 - exitH, exitW, exitH, TRUE);

        updateBoardGeometry(st);
    }

    bool hitTestCell(const AppState* st, int x, int y, int& outRow, int& outCol) {
        if (!st->session) return false;
        int rx = x - st->boardX;
        int ry = y - st->boardY;
        if (rx < 0 || ry < 0) return false;
        int stride = st->cellSize + st->cellGap;
        int col = rx / stride;
        int row = ry / stride;
        if (row >= st->session->rows() || col >= st->session->columns()) return false;
        if (rx % stride >= st->cellSize || ry % stride >= st->cellSize) return false;
        if (st->session->isBlocked(row, col)) return false;
        outRow = row;
        outCol = col;
        return true;
    }

    void refreshStatus(AppState* st) {
        if (!st->session) {
            st->statusText.clear();
            return;
        }
        if (st->session->isFinished()) {
            st->statusText = st->session->statusMessage();
            st->statusIsError = false;
        }
        else if (st->session->inputKind() == InputKind::ChosenLetter) {
            st->statusText = "Turn: " + st->session->currentPlayerName();
        }
        else {
            st->statusText = "Turn: " + st->session->currentPlayerName() +
                " (" + st->session->currentPlayerSymbol() + ")";
        }
    }

    void scheduleNextTurn(HWND hwnd, AppState* st) {
        KillTimer(hwnd, TIMER_AI);
        if (!st->session) return;

        if (st->session->isFinished()) {
            refreshStatus(st);
            InvalidateRect(hwnd, nullptr, FALSE);
            UpdateWindow(hwnd);
            MessageBoxA(hwnd, st->session->statusMessage().c_str(), "Game over", MB_OK | MB_ICONINFORMATION);
            return;
        }

        if (!st->session->currentPlayerIsHuman()) {
            SetTimer(hwnd, TIMER_AI, 500, nullptr);
        }
    }

    void fillPlayerTypes(AppState* st) {
        LRESULT idx = SendMessageA(st->gameBox, CB_GETCURSEL, 0, 0);
        if (idx == CB_ERR || idx < 0 || static_cast<size_t>(idx) >= games().size()) return;
        const GameInfo& g = games()[static_cast<size_t>(idx)];

        for (HWND box : { st->type1Box, st->type2Box }) {
            SendMessageA(box, CB_RESETCONTENT, 0, 0);
            LRESULT i0 = SendMessageA(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Human"));
            SendMessageA(box, CB_SETITEMDATA, static_cast<WPARAM>(i0), static_cast<LPARAM>(bgf::PlayerType::HUMAN));

            LRESULT i1 = SendMessageA(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Random Computer"));
            SendMessageA(box, CB_SETITEMDATA, static_cast<WPARAM>(i1), static_cast<LPARAM>(bgf::PlayerType::RANDOM));

            if (g.hasAI) {
                LRESULT i2 = SendMessageA(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Smart AI"));
                SendMessageA(box, CB_SETITEMDATA, static_cast<WPARAM>(i2), static_cast<LPARAM>(bgf::PlayerType::AI));
            }
            SendMessageA(box, CB_SETCURSEL, 0, 0);
        }
    }

    void onGameChanged(HWND hwnd, AppState* st) {
        LRESULT idx = SendMessageA(st->gameBox, CB_GETCURSEL, 0, 0);
        if (idx == CB_ERR || idx < 0 || static_cast<size_t>(idx) >= games().size()) return;
        st->rulesText = games()[static_cast<size_t>(idx)].rules;
        fillPlayerTypes(st);
        InvalidateRect(hwnd, nullptr, FALSE);
    }

    void onNewGame(HWND hwnd, AppState* st) {
        LRESULT idx = SendMessageA(st->gameBox, CB_GETCURSEL, 0, 0);
        if (idx == CB_ERR || idx < 0 || static_cast<size_t>(idx) >= games().size()) return;
        const GameInfo& g = games()[static_cast<size_t>(idx)];

        if (g.needsDictionary) {
            std::ifstream dic("dic.txt");
            if (!dic.is_open()) {
                MessageBoxA(
                    hwnd,
                    "Could not open 'dic.txt'.\nPlace dic.txt in the working directory next to the executable so Word Tic-Tac-Toe can validate words.",
                    "Missing Dictionary",
                    MB_OK | MB_ICONWARNING
                );
            }
        }

        auto makeConfig = [](HWND nameEdit, HWND typeBox, const char* fallback) {
            std::string name = trim(getWindowTextStd(nameEdit));
            if (name.empty()) name = fallback;
            LRESULT sel = SendMessageA(typeBox, CB_GETCURSEL, 0, 0);
            LRESULT data = (sel != CB_ERR)
                ? SendMessageA(typeBox, CB_GETITEMDATA, static_cast<WPARAM>(sel), 0)
                : static_cast<LRESULT>(bgf::PlayerType::HUMAN);
            return PlayerConfig{ name, static_cast<bgf::PlayerType>(data) };
            };

        PlayerConfig p1 = makeConfig(st->name1Edit, st->type1Box, "Player 1");
        PlayerConfig p2 = makeConfig(st->name2Edit, st->type2Box, "Player 2");

        KillTimer(hwnd, TIMER_AI);
        st->selectedRow = -1;
        st->selectedCol = -1;
        st->hoverRow = -1;
        st->hoverCol = -1;
        st->statusIsError = false;

        st->session = g.create(p1, p2);
        updateBoardGeometry(st);
        refreshStatus(st);
        InvalidateRect(hwnd, nullptr, FALSE);
        scheduleNextTurn(hwnd, st);
    }

    void onCellClicked(HWND hwnd, AppState* st, int row, int col) {
        if (!st->session || st->session->isFinished() || !st->session->currentPlayerIsHuman()) {
            return;
        }
        if (st->session->isBlocked(row, col)) return;

        InputKind kind = st->session->inputKind();

        if (kind == InputKind::MovePiece) {
            bool isOwnPiece = (st->session->cellText(row, col) == st->session->currentPlayerSymbol());
            if (isOwnPiece) {
                st->selectedRow = row;
                st->selectedCol = col;
                st->statusIsError = false;
                refreshStatus(st);
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }
            if (st->selectedRow < 0) return;

            int fromRow = st->selectedRow;
            int fromCol = st->selectedCol;
            st->selectedRow = -1;
            st->selectedCol = -1;

            bool ok = st->session->play(row, col, 0, fromRow, fromCol);
            if (!ok) {
                st->statusText = "Invalid move, try again";
                st->statusIsError = true;
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }
            st->statusIsError = false;
            refreshStatus(st);
            InvalidateRect(hwnd, nullptr, FALSE);
            scheduleNextTurn(hwnd, st);
            return;
        }

        int value = 0;
        if (kind != InputKind::PlayerSymbol) {
            if (!st->session->cellText(row, col).empty()) {
                st->statusText = "Invalid move, try again";
                st->statusIsError = true;
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }
            bool isLetter = (kind == InputKind::ChosenLetter);
            if (!askForValue(hwnd, st, isLetter, value)) {
                return;
            }
        }

        bool ok = st->session->play(row, col, value, -1, -1);
        if (!ok) {
            st->statusText = "Invalid move, try again";
            st->statusIsError = true;
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
        st->statusIsError = false;
        refreshStatus(st);
        InvalidateRect(hwnd, nullptr, FALSE);
        scheduleNextTurn(hwnd, st);
    }

    // ==================================================================
    //                         PAINTING
    // ==================================================================

    void paintTitleBanner(HDC hdc, AppState* st) {
        const char* title = "BOARD GAMES";
        const int titleLen = static_cast<int>(std::strlen(title));
        const int extraSpacing = 8;

        HGDIOBJ oldF = SelectObject(hdc, st->fontTitle);
        SetBkMode(hdc, TRANSPARENT);
        SetTextAlign(hdc, TA_LEFT | TA_TOP);
        SetTextCharacterExtra(hdc, extraSpacing);

        SIZE sz{};
        GetTextExtentPoint32A(hdc, title, titleLen, &sz);
        int textW = sz.cx - extraSpacing;
        int x = (st->clientW - textW) / 2;
        int y = st->bannerY + (st->bannerH - sz.cy) / 2;

        // Soft purple glow
        SetTextColor(hdc, CLR_GLOW);
        const int offsets[8][2] = {
            {-2, 0}, {2, 0}, {0, -2}, {0, 2},
            {-2, -2}, {2, -2}, {-2, 2}, {2, 2}
        };
        for (const auto& off : offsets) {
            TextOutA(hdc, x + off[0], y + off[1], title, titleLen);
        }

        // Crisp violet foreground
        SetTextColor(hdc, CLR_PURPLE_LIT);
        TextOutA(hdc, x, y, title, titleLen);

        SetTextCharacterExtra(hdc, 0);
        SelectObject(hdc, oldF);

        // Gradient side lines + decorative diamonds
        const int cy = st->bannerY + st->bannerH / 2;
        const int gap = 28;
        const int maxLen = 220;
        const int leftEnd = x - gap;
        const int rightStart = x + textW + gap;
        const int leftStart = std::max(24, leftEnd - maxLen);
        const int rightEnd = std::min(st->clientW - 24, rightStart + maxLen);

        auto drawFadeLine = [&](int x0, int x1, bool fadeIn) {
            const int segs = 20;
            if (x1 <= x0) return;
            for (int i = 0; i < segs; ++i) {
                double t = static_cast<double>(i + 1) / segs;
                if (!fadeIn) t = 1.0 - t;
                COLORREF c = RGB(
                    static_cast<int>(GetRValue(CLR_BG) + t * (GetRValue(CLR_PURPLE) - GetRValue(CLR_BG))),
                    static_cast<int>(GetGValue(CLR_BG) + t * (GetGValue(CLR_PURPLE) - GetGValue(CLR_BG))),
                    static_cast<int>(GetBValue(CLR_BG) + t * (GetBValue(CLR_PURPLE) - GetBValue(CLR_BG)))
                );
                HPEN pen = CreatePen(PS_SOLID, 2, c);
                HGDIOBJ oldP = SelectObject(hdc, pen);
                int sx0 = x0 + (x1 - x0) * i / segs;
                int sx1 = x0 + (x1 - x0) * (i + 1) / segs;
                MoveToEx(hdc, sx0, cy, nullptr);
                LineTo(hdc, sx1, cy);
                SelectObject(hdc, oldP);
                DeleteObject(pen);
            }
            };

        drawFadeLine(leftStart, leftEnd - 10, true);
        drawFadeLine(rightStart + 10, rightEnd, false);

        auto drawDiamond = [&](int cx) {
            POINT pts[4] = { {cx, cy - 6}, {cx + 6, cy}, {cx, cy + 6}, {cx - 6, cy} };
            HBRUSH br = CreateSolidBrush(CLR_PURPLE);
            HPEN pen = CreatePen(PS_NULL, 0, CLR_PURPLE);
            HGDIOBJ oldB = SelectObject(hdc, br);
            HGDIOBJ oldP = SelectObject(hdc, pen);
            Polygon(hdc, pts, 4);
            SelectObject(hdc, oldB);
            SelectObject(hdc, oldP);
            DeleteObject(br);
            DeleteObject(pen);
            };
        if (leftEnd > 32) drawDiamond(leftEnd);
        if (rightStart < st->clientW - 32) drawDiamond(rightStart);
    }

    COLORREF cellTextColor(const std::string& text, InputKind kind) {
        if (kind == InputKind::ChosenLetter) {
            return CLR_TEXT;
        }
        bool isNum = !text.empty() && std::all_of(text.begin(), text.end(), [](unsigned char c) {
            return std::isdigit(c) != 0;
            });
        if (isNum) {
            int n = std::atoi(text.c_str());
            return (n % 2 != 0) ? CLR_INDIGO : CLR_PINK;
        }
        if (text == "X" || text == "x" || text == "S" || text == "s") {
            return CLR_INDIGO;
        }
        if (text == "O" || text == "o" || text == "U" || text == "u") {
            return CLR_PINK;
        }
        return CLR_TEXT;
    }

    void paintAll(HDC hdc, AppState* st) {
        RECT full{ 0, 0, st->clientW, st->clientH };
        fillSolid(hdc, full, CLR_BG);

        paintTitleBanner(hdc, st);

        SetBkMode(hdc, TRANSPARENT);

        // Subtitle
        HGDIOBJ oldF = SelectObject(hdc, st->fontSubtitle);
        SetTextColor(hdc, CLR_TEXT_MUTED);
        RECT subRc{ 0, st->subtitleY, st->clientW, st->subtitleY + 20 };
        DrawTextA(hdc, "Pick a game, set up the players, and play.", -1, &subRc,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        // Setup card
        drawRoundRect(hdc, st->cardRect, 14, CLR_CARD, CLR_BORDER, 1);

        // Field captions
        SelectObject(hdc, st->fontCaption);
        SetTextColor(hdc, CLR_TEXT_MUTED);
        DrawTextA(hdc, "GAME", -1, &st->gameCaptionRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextA(hdc, "PLAYER 1", -1, &st->p1CaptionRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextA(hdc, "PLAYER 2", -1, &st->p2CaptionRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // Rules text
        SelectObject(hdc, st->fontBody);
        SetTextColor(hdc, CLR_RULES_TEXT);
        DrawTextA(hdc, st->rulesText.c_str(), -1, &st->rulesRect, DT_LEFT | DT_TOP | DT_WORDBREAK);

        // Rounded containers behind borderless EDIT controls
        drawRoundRect(hdc, st->name1BoxRect, 8, CLR_INPUT_BG, CLR_BORDER, 1);
        drawRoundRect(hdc, st->name2BoxRect, 8, CLR_INPUT_BG, CLR_BORDER, 1);

        // Status pill
        if (!st->statusText.empty()) {
            SelectObject(hdc, st->fontBold);
            SIZE sz{};
            GetTextExtentPoint32A(hdc, st->statusText.c_str(), static_cast<int>(st->statusText.size()), &sz);
            int pillW = std::clamp(static_cast<int>(sz.cx) + 46, 170, st->clientW - 72);
            int pillX = (st->clientW - pillW) / 2;
            RECT pillRc{ pillX, st->statusTop, pillX + pillW, st->statusTop + st->statusH };
            drawRoundRect(hdc, pillRc, 8, CLR_INPUT_BG, st->statusIsError ? CLR_PINK : CLR_BORDER, 1);
            SetTextColor(hdc, st->statusIsError ? CLR_ERROR_TEXT : CLR_TEXT);
            DrawTextA(hdc, st->statusText.c_str(), -1, &pillRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        // Board grid
        if (st->session && st->fontCell) {
            int rows = st->session->rows();
            int cols = st->session->columns();
            bool finished = st->session->isFinished();
            bool humanTurn = st->session->currentPlayerIsHuman();
            InputKind kind = st->session->inputKind();
            int radius = std::min(10, std::max(4, st->cellSize / 4));

            SelectObject(hdc, st->fontCell);

            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    if (st->session->isBlocked(r, c)) continue;

                    int cx = st->boardX + c * (st->cellSize + st->cellGap);
                    int cy = st->boardY + r * (st->cellSize + st->cellGap);
                    RECT cellRc{ cx, cy, cx + st->cellSize, cy + st->cellSize };

                    bool selected = (r == st->selectedRow && c == st->selectedCol);
                    bool hovered = (!finished && humanTurn && r == st->hoverRow && c == st->hoverCol);

                    COLORREF bg = selected ? CLR_CELL_SEL : (hovered ? CLR_CELL_HOVER : CLR_CELL_BG);
                    COLORREF border = selected ? CLR_INDIGO : (hovered ? CLR_ACCENT : CLR_BORDER);
                    drawRoundRect(hdc, cellRc, radius, bg, border, 2);

                    std::string text = st->session->cellText(r, c);
                    if (!text.empty()) {
                        SetTextColor(hdc, selected ? RGB(255, 255, 255) : cellTextColor(text, kind));
                        DrawTextA(hdc, text.c_str(), -1, &cellRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    }
                }
            }
        }

        SelectObject(hdc, oldF);
    }

    // ==================================================================
    //                         MAIN WINDOW PROC
    // ==================================================================

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        AppState* st = reinterpret_cast<AppState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));

        switch (msg) {
        case WM_NCCREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTA*>(lParam);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return DefWindowProcA(hwnd, msg, wParam, lParam);
        }

        case WM_CREATE: {
            if (!st) return -1;

            st->fontTitle = makeFont(36, FW_BLACK);
            st->fontSubtitle = makeFont(14, FW_NORMAL);
            st->fontCaption = makeFont(11, FW_BOLD);
            st->fontBody = makeFont(14, FW_NORMAL);
            st->fontBold = makeFont(14, FW_BOLD);
            st->fontInput = makeFont(14, FW_NORMAL);

            st->brushBg = CreateSolidBrush(CLR_BG);
            st->brushCard = CreateSolidBrush(CLR_CARD);
            st->brushInput = CreateSolidBrush(CLR_INPUT_BG);

            auto createCombo = [&](int id) {
                HWND cb = CreateWindowExA(
                    0, "COMBOBOX", "",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
                    CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
                    0, 0, 120, 200,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                    st->hInst, nullptr
                );
                SendMessageA(cb, WM_SETFONT, reinterpret_cast<WPARAM>(st->fontInput), TRUE);
                SendMessageA(cb, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), 24);
                SendMessageA(cb, CB_SETITEMHEIGHT, 0, 26);
                return cb;
                };

            auto createEdit = [&](int id, const char* initial) {
                HWND ed = CreateWindowExA(
                    0, "EDIT", initial,
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                    0, 0, 120, 18,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                    st->hInst, nullptr
                );
                SendMessageA(ed, WM_SETFONT, reinterpret_cast<WPARAM>(st->fontInput), TRUE);
                return ed;
                };

            st->gameBox = createCombo(ID_GAME_BOX);
            st->newGameBtn = CreateWindowExA(
                0, "BUTTON", "New Game",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                0, 0, 110, 30,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_NEWGAME)),
                st->hInst, nullptr
            );

            st->name1Edit = createEdit(ID_NAME1_EDIT, "Player 1");
            st->type1Box = createCombo(ID_TYPE1_BOX);
            st->name2Edit = createEdit(ID_NAME2_EDIT, "Player 2");
            st->type2Box = createCombo(ID_TYPE2_BOX);

            st->exitBtn = CreateWindowExA(
                0, "BUTTON", "Exit",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                0, 0, 84, 34,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_EXIT)),
                st->hInst, nullptr
            );

            for (const GameInfo& g : games()) {
                SendMessageA(st->gameBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(g.title.c_str()));
            }
            SendMessageA(st->gameBox, CB_SETCURSEL, 0, 0);

            layoutControls(hwnd, st);
            onGameChanged(hwnd, st);
            onNewGame(hwnd, st);
            return 0;
        }

        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 780;
            mmi->ptMinTrackSize.y = 620;
            return 0;
        }

        case WM_SIZE:
            if (st) {
                layoutControls(hwnd, st);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_CTLCOLOREDIT: {
            if (!st) break;
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, CLR_TEXT);
            SetBkColor(hdc, CLR_INPUT_BG);
            return reinterpret_cast<LRESULT>(st->brushInput);
        }

        case WM_CTLCOLORLISTBOX: {
            if (!st) break;
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, CLR_TEXT);
            SetBkColor(hdc, CLR_INPUT_BG);
            return reinterpret_cast<LRESULT>(st->brushInput);
        }

        case WM_CTLCOLORBTN: {
            if (!st) break;
            HWND btn = reinterpret_cast<HWND>(lParam);
            if (btn == st->newGameBtn) return reinterpret_cast<LRESULT>(st->brushCard);
            return reinterpret_cast<LRESULT>(st->brushBg);
        }

        case WM_MEASUREITEM: {
            auto* mis = reinterpret_cast<LPMEASUREITEMSTRUCT>(lParam);
            if (mis && (mis->CtlID == ID_GAME_BOX || mis->CtlID == ID_TYPE1_BOX || mis->CtlID == ID_TYPE2_BOX)) {
                mis->itemHeight = 26;
                return TRUE;
            }
            break;
        }

        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
            if (!st || !dis) break;

            if (dis->CtlID == ID_BTN_NEWGAME || dis->CtlID == ID_BTN_EXIT) {
                bool isNew = (dis->CtlID == ID_BTN_NEWGAME);
                bool pressed = (dis->itemState & ODS_SELECTED) != 0;
                fillSolid(dis->hDC, dis->rcItem, isNew ? CLR_CARD : CLR_BG);
                COLORREF bg = isNew ? (pressed ? CLR_BTN_NEW_DN : CLR_BTN_NEW)
                    : (pressed ? CLR_BTN_EX_DN : CLR_BTN_EXIT);
                drawRoundRect(dis->hDC, dis->rcItem, 8, bg, bg, 0);
                SetBkMode(dis->hDC, TRANSPARENT);
                SetTextColor(dis->hDC, RGB(255, 255, 255));
                HGDIOBJ oldF = SelectObject(dis->hDC, st->fontBold);
                RECT rc = dis->rcItem;
                DrawTextA(dis->hDC, isNew ? "New Game" : "Exit", -1, &rc,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(dis->hDC, oldF);
                return TRUE;
            }

            if (dis->CtlID == ID_GAME_BOX || dis->CtlID == ID_TYPE1_BOX || dis->CtlID == ID_TYPE2_BOX) {
                bool isEditField = (dis->itemState & ODS_COMBOBOXEDIT) != 0;
                bool isSelected = (dis->itemState & ODS_SELECTED) != 0;
                COLORREF bg = (!isEditField && isSelected) ? CLR_ACCENT : CLR_INPUT_BG;
                fillSolid(dis->hDC, dis->rcItem, bg);

                if (dis->itemID != static_cast<UINT>(-1)) {
                    LRESULT len = SendMessageA(dis->hwndItem, CB_GETLBTEXTLEN, dis->itemID, 0);
                    if (len != CB_ERR && len > 0) {
                        std::string buf(static_cast<size_t>(len) + 1, '\0');
                        SendMessageA(dis->hwndItem, CB_GETLBTEXT, dis->itemID, reinterpret_cast<LPARAM>(&buf[0]));
                        buf.resize(static_cast<size_t>(len));
                        SetBkMode(dis->hDC, TRANSPARENT);
                        SetTextColor(dis->hDC, CLR_TEXT);
                        HGDIOBJ oldF = SelectObject(dis->hDC, st->fontInput);
                        RECT rc = dis->rcItem;
                        rc.left += 10;
                        DrawTextA(dis->hDC, buf.c_str(), -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                        SelectObject(dis->hDC, oldF);
                    }
                }
                return TRUE;
            }
            break;
        }

        case WM_PAINT: {
            if (!st) break;
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, st->clientW, st->clientH);
            HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

            paintAll(memDC, st);

            BitBlt(hdc, 0, 0, st->clientW, st->clientH, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!st) break;
            if (!st->trackingLeave) {
                TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
                st->trackingLeave = true;
            }
            int r = -1, c = -1;
            hitTestCell(st, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), r, c);
            if (r != st->hoverRow || c != st->hoverCol) {
                st->hoverRow = r;
                st->hoverCol = c;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSELEAVE:
            if (st) {
                st->trackingLeave = false;
                if (st->hoverRow != -1 || st->hoverCol != -1) {
                    st->hoverRow = -1;
                    st->hoverCol = -1;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;

        case WM_SETCURSOR: {
            if (!st) break;
            HWND target = reinterpret_cast<HWND>(wParam);
            if (target == st->newGameBtn || target == st->exitBtn) {
                SetCursor(LoadCursorA(nullptr, IDC_HAND));
                return TRUE;
            }
            if (LOWORD(lParam) == HTCLIENT && st->session &&
                !st->session->isFinished() && st->session->currentPlayerIsHuman() &&
                st->hoverRow >= 0 && st->hoverCol >= 0) {
                SetCursor(LoadCursorA(nullptr, IDC_HAND));
                return TRUE;
            }
            break;
        }

        case WM_LBUTTONDOWN: {
            if (!st) break;
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            if (PtInRect(&st->name1BoxRect, pt)) {
                SetFocus(st->name1Edit);
                return 0;
            }
            if (PtInRect(&st->name2BoxRect, pt)) {
                SetFocus(st->name2Edit);
                return 0;
            }
            SetFocus(hwnd);
            int r = -1, c = -1;
            if (hitTestCell(st, pt.x, pt.y, r, c)) {
                onCellClicked(hwnd, st, r, c);
            }
            return 0;
        }

        case WM_COMMAND: {
            if (!st) break;
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            if (id == ID_GAME_BOX && code == CBN_SELCHANGE) {
                onGameChanged(hwnd, st);
                return 0;
            }
            if (id == ID_BTN_NEWGAME && code == BN_CLICKED) {
                onNewGame(hwnd, st);
                return 0;
            }
            if (id == ID_BTN_EXIT && code == BN_CLICKED) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }

        case WM_TIMER: {
            if (st && wParam == TIMER_AI) {
                KillTimer(hwnd, TIMER_AI);
                if (!st->session || st->session->isFinished() || st->session->currentPlayerIsHuman()) {
                    return 0;
                }
                if (!st->session->playComputerTurn()) {
                    st->statusText = "The computer could not make a move";
                    st->statusIsError = true;
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                st->statusIsError = false;
                refreshStatus(st);
                InvalidateRect(hwnd, nullptr, FALSE);
                scheduleNextTurn(hwnd, st);
                return 0;
            }
            break;
        }

        case WM_DESTROY: {
            KillTimer(hwnd, TIMER_AI);
            if (st) {
                auto delObj = [](HGDIOBJ obj) { if (obj) DeleteObject(obj); };
                delObj(st->fontTitle);
                delObj(st->fontSubtitle);
                delObj(st->fontCaption);
                delObj(st->fontBody);
                delObj(st->fontBold);
                delObj(st->fontInput);
                delObj(st->fontCell);
                delObj(st->brushBg);
                delObj(st->brushCard);
                delObj(st->brushInput);
            }
            PostQuitMessage(0);
            return 0;
        }
        }

        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

} // namespace

// ==================================================================
//                         WINMAIN ENTRY POINT
// ==================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.lpszClassName = "BoardGamesWin32Class";
    if (!RegisterClassExA(&wc)) return 1;

    WNDCLASSEXA pc{};
    pc.cbSize = sizeof(pc);
    pc.lpfnWndProc = InputDlgProc;
    pc.hInstance = hInstance;
    pc.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    pc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    pc.lpszClassName = "BoardGamesInputPopupClass";
    if (!RegisterClassExA(&pc)) return 1;

    AppState state;
    state.hInst = hInstance;

    const int initW = 1120;
    const int initH = 760;
    int posX = std::max(0, (GetSystemMetrics(SM_CXSCREEN) - initW) / 2);
    int posY = std::max(0, (GetSystemMetrics(SM_CYSCREEN) - initH) / 2);

    HWND hwnd = CreateWindowExA(
        0,
        "BoardGamesWin32Class",
        "Board Games",
        WS_OVERLAPPEDWINDOW,
        posX, posY, initW, initH,
        nullptr, nullptr, hInstance, &state
    );
    if (!hwnd) return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}