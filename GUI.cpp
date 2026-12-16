#define NOMINMAX
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <ctime>
#include <fstream>
#include <functional>
#include "XO_Game.h"
#include "InfinityXO_Game.h"
#include "Numerical_Game.h"
#include "PyramidGame.h"
#include "4x4_XO_Game.h"
#include "Misere_TicTacToe.h"
#include "Diamond_TicTacToe.h"
#include "memory_game.h"
#include "four_in_a_row.h"
#include "sus.h"
#include "FiveByFive.h"
#include "WordTicTacToe.h"
#include "dic_data.h"

std::shared_ptr<bgf::Player<char>> make_misere_player(const std::string&, char, int);
std::shared_ptr<bgf::Player<char>> make_diamond_player(const std::string&, char, int);

enum { XO, INF, NUM, PYR, FOUR4, DIA, MIS, MEM, C4, SUS, FIVE, WORDG };
static const wchar_t* TITLES[] = {L"Classic X-O", L"Infinity X-O", L"Numerical X-O", L"Pyramid X-O", L"4×4 X-O", L"Diamond",
    L"Misère", L"Memory X-O", L"Four in a Row", L"SUS", L"5×5 X-O", L"Word X-O"};
static const wchar_t* RULES[] = {
    L"Get three in a row.", L"Only 3 marks each: your oldest one disappears.",
    L"Pick a number. Any line adding to 15 wins.", L"Three in a row on the pyramid.",
    L"Click your piece, then an empty neighbour. Three in a row wins.", L"Make a line of 3 and a line of 4 in different directions.",
    L"Making three in a row LOSES.", L"Marks are hidden. Remember where they are.", L"Click a column. Connect four.",
    L"Place S or U. Each S-U-S you complete scores a point.", L"24 moves. Most three-in-a-rows wins.",
    L"Type or pick a letter. Complete a real 3-letter word."};
static const COLORREF ACCENT[] = {0x6B6BFF, 0x3D9DFF, 0x4BC9FF, 0x77C94C, 0xC4C42E, 0xF0A33D,
    0xF06C7C, 0xE266B0, 0x9A5CF2, 0x5C8CFF, 0x57B86A, 0xD98E4A};
const COLORREF BG = RGB(30,27,58), PANEL = RGB(52,47,94), CELL = RGB(245,243,255), INK = RGB(30,27,58),
               XCOL = RGB(239,71,111), OCOL = RGB(17,138,178), WHITE = RGB(255,255,255);

struct View {
    std::vector<std::vector<std::wstring>> cells;
    int turn, winner; bgf::Status status; bool human;
};
struct Session {
    virtual ~Session() = default;
    virtual View view() = 0;
    virtual bool play(int r, int c, int sym, int orow, int ocol) = 0;
    virtual bool ai() = 0;
};
template <class T> struct Game : Session {
    std::shared_ptr<bgf::Board<T>> b; bgf::GameEngine<T> e; bool reveal;
    Game(std::shared_ptr<bgf::Board<T>> b, std::array<std::shared_ptr<bgf::Player<T>>,2> p, bool hidden)
        : b(b), e(b, p, nullptr), reveal(hidden) {}
    View view() override {
        bool over = e.get_status() != bgf::Status::PLAYING;
        auto m = (reveal && over) ? b->get_board_matrix() : b->get_display_matrix();
        View v{{}, e.current(), e.get_winner(), e.get_status(), e.player(e.current()).get_type() == bgf::PlayerType::HUMAN};
        for (auto& row : m) {
            v.cells.emplace_back();
            for (T x : row) v.cells.back().push_back(x == 0 || x == ' ' ? L"" :
                sizeof(T) > 1 ? std::to_wstring((int)x) : std::wstring(1, (wchar_t)x));
        }
        return v;
    }
    bool play(int r, int c, int s, int orow, int ocol) override {
        T sym = s ? (T)s : e.player(e.current()).get_symbol();
        return e.submit_move(orow < 0 ? bgf::Move<T>(r, c, sym) : bgf::Move<T>(r, c, sym, orow, ocol));
    }
    bool ai() override { return e.step_ai(); }
};

static HWND win, edits[2];
static int screen = 0, game = 0, types[2] = {0, 0}, pick = 0, selR = -1, selC = -1, scoreS = 0, scoreU = 0;
static std::wstring names[2], note;
static std::unique_ptr<Session> session;
static std::shared_ptr<SUSBoard> sus;
static std::vector<std::pair<RECT, std::function<void()>>> hits;

bool hasSmart() { return game != NUM && game != FIVE && game != WORDG; }
std::string utf8(const std::wstring& w) {
    std::string s(WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,0,0,0,0), 0);
    WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,&s[0],(int)s.size(),0,0);
    s.resize(s.size() - 1); return s;
}
std::shared_ptr<bgf::Player<char>> mk(int i) {
    std::string n = utf8(names[i]);
    char s = game == SUS ? "SU"[i] : "XO"[i];
    int t = types[i];
    if (game == MIS) return make_misere_player(n, s, t + 1);
    if (game == DIA) return make_diamond_player(n, s, t + 1);
    if (t == 0) return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
    if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
    if (game == INF) return std::make_shared<InfinityXOMinimaxPlayer>(n, s);
    if (game == FOUR4) return std::make_shared<XO4x4_MinimaxPlayer>(n, s);
    if (game == MEM) return std::make_shared<MemoryAIPlayer>(n, s);
    if (game == C4) return std::make_shared<FourInARowAIPlayer>(n, s);
    if (game == SUS) return std::make_shared<SUSMinimaxPlayer>(n, s);
    return std::make_shared<XOMinimaxPlayer>(n, s);
}
void start() {
    selR = selC = -1; note = L""; pick = game == WORDG ? 'A' : 0;
    if (game == NUM) {
        std::array<std::shared_ptr<bgf::Player<int>>,2> p;
        for (int i = 0; i < 2; ++i) {
            if (types[i]) p[i] = std::make_shared<bgf::RandomPlayer<int>>(utf8(names[i]), i + 1);
            else p[i] = std::make_shared<bgf::Player<int>>(utf8(names[i]), i + 1, bgf::PlayerType::HUMAN);
        }
        session = std::make_unique<Game<int>>(std::make_shared<NumericalBoard>(), p, false);
    } else {
        std::shared_ptr<bgf::Board<char>> b;
        switch (game) {
            case XO: b = std::make_shared<XOBoard>(); break;
            case INF: b = std::make_shared<InfinityXOBoard>(); break;
            case PYR: b = std::make_shared<PyramidBoard>(); break;
            case FOUR4: b = std::make_shared<XO4x4_Board>(); break;
            case DIA: b = std::make_shared<DiamondBoard>(); break;
            case MIS: b = std::make_shared<MisereBoard>(); break;
            case MEM: b = std::make_shared<MemoryBoard>(); break;
            case C4: b = std::make_shared<FourInARowBoard>(); break;
            case SUS: b = sus = std::make_shared<SUSBoard>(); break;
            case FIVE: b = std::make_shared<FiveByFiveBoard>(); break;
            default: {
                char dir[MAX_PATH]; GetTempPathA(MAX_PATH, dir);
                std::string path = std::string(dir) + "boardgame_dic.txt";
                std::ofstream(path) << DIC;
                b = std::make_shared<WordBoard>(path);
            }
        }
        session = std::make_unique<Game<char>>(b, std::array<std::shared_ptr<bgf::Player<char>>,2>{mk(0), mk(1)}, game == MEM);
    }
}
void go(int s) {
    screen = s;
    for (int i = 0; i < 2; ++i) ShowWindow(edits[i], s == 1 ? SW_SHOW : SW_HIDE);
    KillTimer(win, 1);
    if (s == 2) { start(); SetTimer(win, 1, 600, 0); }
    SetFocus(win);
}

void box(HDC d, RECT r, COLORREF fill, int round = 18) {
    HBRUSH b = CreateSolidBrush(fill); HGDIOBJ ob = SelectObject(d, b), op = SelectObject(d, GetStockObject(NULL_PEN));
    RoundRect(d, r.left, r.top, r.right, r.bottom, round, round);
    SelectObject(d, ob); SelectObject(d, op); DeleteObject(b);
}
void text(HDC d, RECT r, const std::wstring& s, int size, COLORREF col, UINT fmt = DT_CENTER|DT_VCENTER|DT_SINGLELINE) {
    HFONT f = CreateFontW(-size,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    HGDIOBJ o = SelectObject(d, f); SetTextColor(d, col); DrawTextW(d, s.c_str(), -1, &r, fmt|DT_NOPREFIX);
    SelectObject(d, o); DeleteObject(f);
}
void button(HDC d, RECT r, const std::wstring& s, COLORREF fill, std::function<void()> f, int size = 18) {
    box(d, r, fill); text(d, r, s, size, fill == CELL || fill == ACCENT[NUM] ? INK : WHITE);
    hits.push_back({r, f});
}

void click(int r, int c) {
    View v = session->view();
    if (v.status != bgf::Status::PLAYING || !v.human) return;
    note = L"";
    if (game == FOUR4) {
        const wchar_t* me = v.turn ? L"O" : L"X";
        if (v.cells[r][c] == me) { selR = r; selC = c; return; }
        if (selR < 0) { note = L"Pick one of your own pieces first."; return; }
        if (session->play(r, c, 0, selR, selC)) selR = selC = -1;
        else note = L"Move to an empty cell next to your piece.";
    } else {
        if (game == NUM && (!pick || pick % 2 == v.turn)) { note = L"Pick one of your numbers below."; return; }
        if (!session->play(r, c, (game == NUM || game == WORDG) ? pick : 0, -1, -1)) note = L"That move isn't allowed.";
        else if (game == NUM) pick = 0;
    }
    SetTimer(win, 1, 600, 0);
}

void paint(HDC d, int W, int H) {
    hits.clear(); SetBkMode(d, TRANSPARENT);
    box(d, {-20,-20,W+20,H+20}, BG);
    if (screen == 0) {
        text(d, {0,18,W,70}, L"FCAI Board Games", 36, WHITE);
        text(d, {0,70,W,96}, L"Choose a game", 17, RGB(190,185,230));
        for (int i = 0; i < 12; ++i) {
            int x = 30 + (i%3)*250, y = 112 + (i/3)*128;
            button(d, {x,y,x+236,y+114}, TITLES[i], ACCENT[i], [i]{ game = i; types[0] = types[1] = 0; go(1); }, 23);
        }
        return;
    }
    button(d, {20,20,120,58}, L"Menu", PANEL, []{ go(0); });
    text(d, {0,18,W,62}, TITLES[game], 30, ACCENT[game]);
    text(d, {20,68,W-20,96}, RULES[game], 16, RGB(200,196,235));
    if (screen == 1) {
        for (int i = 0; i < 2; ++i) {
            int y = 130 + i*180;
            box(d, {110,y,690,y+160}, PANEL);
            std::wstring who = L"Player " + std::to_wstring(i+1);
            if (game == NUM) who += i ? L" (even numbers)" : L" (odd numbers)";
            else who += std::wstring(L" (") + (wchar_t)(game == SUS ? "SU"[i] : "XO"[i]) + L")";
            text(d, {135,y+10,665,y+42}, who, 20, i ? RGB(90,200,240) : RGB(255,130,160));
            const wchar_t* t[] = {L"Human", L"Random", L"Smart AI"};
            for (int k = 0; k < (hasSmart() ? 3 : 2); ++k)
                button(d, {135+k*180,y+100,305+k*180,y+142}, t[k], types[i] == k ? ACCENT[game] : BG, [i,k]{ types[i] = k; });
        }
        button(d, {260,510,540,570}, L"Start game", ACCENT[game], []{
            for (int i = 0; i < 2; ++i) {
                wchar_t buf[24]; GetWindowTextW(edits[i], buf, 24);
                names[i] = *buf ? buf : (i ? L"Player 2" : L"Player 1");
            }
            go(2);
        }, 22);
        return;
    }
    View v = session->view();
    std::wstring status = v.status == bgf::Status::WIN ? names[v.winner] + L" wins!" :
        v.status == bgf::Status::DRAW ? L"It's a draw." : names[v.turn] + L"'s turn";
    text(d, {0,100,W,136}, status, 23, v.status == bgf::Status::PLAYING ? (v.turn ? RGB(90,200,240) : RGB(255,130,160)) : ACCENT[NUM]);
    if (game == SUS) text(d, {0,134,W,158}, L"S: " + std::to_wstring(sus->get_score('S')) + L"    U: " + std::to_wstring(sus->get_score('U')), 17, WHITE);
    int R = v.cells.size(), C = v.cells[0].size();
    int s = std::min(104, std::min(700 / C, 360 / R)), x0 = (W - C*s) / 2, y0 = 165;
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) {
        std::wstring m = v.cells[r][c];
        if (m == L"#" || (game == DIA && abs(r-2) + abs(c-2) > 2)) continue;
        RECT q = {x0+c*s+3, y0+r*s+3, x0+(c+1)*s-3, y0+(r+1)*s-3};
        box(d, q, r == selR && c == selC ? ACCENT[NUM] : CELL, game == C4 ? s : 18);
        COLORREF col = (m == L"X" || m == L"S") ? XCOL : (m == L"O" || m == L"U") ? OCOL : INK;
        if (game == NUM && !m.empty()) col = (m[0]-L'0') % 2 ? XCOL : OCOL;
        if (game == C4 && !m.empty()) box(d, {q.left+5,q.top+5,q.right-5,q.bottom-5}, col, s);
        else text(d, q, m, s*3/5, col);
        hits.push_back({q, [r,c]{ click(r,c); }});
    }
    if (game == NUM && v.status == bgf::Status::PLAYING) {
        int k = 0;
        for (int n = v.turn ? 2 : 1; n <= 9; n += 2) {
            bool used = false;
            for (auto& row : v.cells) for (auto& m : row) used |= m == std::to_wstring(n);
            if (used) continue;
            int x = 250 + 62*k++;
            button(d, {x,535,x+54,585}, std::to_wstring(n), pick == n ? ACCENT[NUM] : PANEL, [n]{ pick = n; }, 24);
        }
    }
    if (game == WORDG) for (int i = 0; i < 26; ++i) {
        int x = 140 + (i%13)*40, y = 530 + (i/13)*40, ch = 'A' + i;
        button(d, {x,y,x+36,y+36}, std::wstring(1, ch), pick == ch ? ACCENT[NUM] : PANEL, [ch]{ pick = ch; });
    }
    text(d, {0,610,W,636}, note, 17, ACCENT[NUM]);
    button(d, {230,640,390,686}, L"Play again", ACCENT[game], []{ go(2); });
    button(d, {410,640,570,686}, L"Change players", PANEL, []{ go(1); });
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT rc; GetClientRect(h, &rc);
        HDC mem = CreateCompatibleDC(dc); HBITMAP bm = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(mem, bm); paint(mem, rc.right, rc.bottom);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old); DeleteObject(bm); DeleteDC(mem); EndPaint(h, &ps); return 0;
    }
    case WM_LBUTTONUP: {
        POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        for (auto& hit : hits) if (PtInRect(&hit.first, p)) { auto f = hit.second; f(); break; }
        InvalidateRect(h, 0, FALSE); return 0;
    }
    case WM_CHAR:
        if (screen == 2 && game == WORDG && iswalpha(w) && w < 128) { pick = towupper(w); InvalidateRect(h, 0, FALSE); }
        return 0;
    case WM_TIMER:
        if (screen == 2) { View v = session->view(); if (v.status == bgf::Status::PLAYING && !v.human) { session->ai(); InvalidateRect(h, 0, FALSE); } }
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    srand((unsigned)time(0));
    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = L"FCAIGames"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    RegisterClassW(&wc);
    DWORD style = WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT r = {0,0,800,700}; AdjustWindowRect(&r, style, FALSE);
    win = CreateWindowW(wc.lpszClassName, L"FCAI Board Games", style, CW_USEDEFAULT, 0, r.right-r.left, r.bottom-r.top, 0, 0, inst, 0);
    HFONT f = CreateFontW(-20,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    for (int i = 0; i < 2; ++i) {
        edits[i] = CreateWindowW(L"EDIT", i ? L"Player 2" : L"Player 1", WS_CHILD|WS_BORDER|ES_CENTER|ES_AUTOHSCROLL, 250, 180+i*180, 300, 34, win, 0, inst, 0);
        SendMessageW(edits[i], WM_SETFONT, (WPARAM)f, TRUE); SendMessageW(edits[i], EM_LIMITTEXT, 18, 0);
    }
    ShowWindow(win, show);
    MSG msg; while (GetMessageW(&msg, 0, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
