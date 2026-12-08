/* SPDX-License-Identifier: GPL-3.0-or-later */
#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0400
#include <windows.h>
#include <commdlg.h>
#include "reader.h"

#define ID_OPEN 101
#define ID_EXIT 102
static HWND output;
static void report(void *ctx, const char *line) {
    HWND w = (HWND)ctx;
    int n = GetWindowTextLengthA(w);
    if (n > 240000)
        return;
    SendMessageA(w, EM_SETSEL, n, n);
    SendMessageA(w, EM_REPLACESEL, FALSE, (LPARAM)line);
    SendMessageA(w, EM_REPLACESEL, FALSE, (LPARAM) "\r\n");
}
static void open_file(HWND w) {
    OPENFILENAMEA ofn;
    char path[MAX_PATH] = "";
    int rc;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = w;
    ofn.lpstrFilter = "Money files (*.mny;*.mbf)\0*.mny;*.mbf\0All files\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameA(&ofn))
        return;
    SetWindowTextA(output, "");
    report(output, "SunRise 2000 - read-only inspection");
    report(output, path);
    rc = inspect_money(path, report, output);
    report(output, rc == 0   ? "Inspection complete."
                   : rc == 2 ? "Partial inspection. Review warnings."
                             : "Inspection unavailable.");
}
static LRESULT CALLBACK window_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HMENU bar = CreateMenu(), file = CreatePopupMenu();
        AppendMenuA(file, MF_STRING, ID_OPEN, "&Open Money file...");
        AppendMenuA(file, MF_SEPARATOR, 0, 0);
        AppendMenuA(file, MF_STRING, ID_EXIT, "E&xit");
        AppendMenuA(bar, MF_POPUP, (UINT_PTR)file, "&File");
        SetMenu(w, bar);
        output = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT",
                                 "SunRise 2000\r\nFile > Open Money file to inspect a "
                                 "database.\r\nOriginal files are never modified.",
                                 WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
                                     ES_READONLY | WS_VSCROLL,
                                 0, 0, 0, 0, w, 0, ((LPCREATESTRUCT)lp)->hInstance, 0);
        SendMessage(output, EM_LIMITTEXT, 262144, 0);
        SendMessage(output, WM_SETFONT, (WPARAM)GetStockObject(ANSI_FIXED_FONT), TRUE);
        return 0;
    }
    case WM_SIZE:
        MoveWindow(output, 8, 8, LOWORD(lp) > 16 ? LOWORD(lp) - 16 : 0,
                   HIWORD(lp) > 16 ? HIWORD(lp) - 16 : 0, TRUE);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == ID_OPEN)
            open_file(w);
        if (LOWORD(wp) == ID_EXIT)
            DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(w, msg, wp, lp);
}
int WINAPI WinMain(HINSTANCE h, HINSTANCE old, LPSTR cmd, int show) {
    WNDCLASSA wc;
    HWND w;
    MSG msg;
    int r;
    (void)old;
    (void)cmd;
    ZeroMemory(&wc, sizeof(wc));
    wc.hInstance = h;
    wc.lpfnWndProc = window_proc;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SunRise2000";
    if (!RegisterClassA(&wc))
        return 1;
    w = CreateWindowA(wc.lpszClassName, "HB SunRise 2000", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                      CW_USEDEFAULT, 740, 510, 0, 0, h, 0);
    if (!w)
        return 1;
    ShowWindow(w, show);
    UpdateWindow(w);
    while ((r = GetMessage(&msg, 0, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return r < 0 ? 1 : (int)msg.wParam;
}
