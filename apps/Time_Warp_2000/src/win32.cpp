#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0500
#define _WIN32_WINNT 0x0500
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include "engine.h"
#include "resource.h"

namespace {
enum {
    ID_NEW = 200,
    ID_OPEN,
    ID_SAVE,
    ID_SAVEAS,
    ID_EXIT,
    ID_UNDO,
    ID_CUT,
    ID_COPY,
    ID_PASTE,
    ID_RUN,
    ID_STOP,
    ID_CLEAR,
    ID_ABOUT,
    ID_LANG,
    ID_EDITOR
};
HINSTANCE instance;
HWND mainWindow, editor, output, canvas, language, status;
HWND buttons[5];
HMENU menu;
HFONT fixedFont;
std::string path;
std::vector<tw::Line> drawing;
bool running = false, stop = false, dirty = false, loading = false;
const char *names[] = {"BASIC", "PILOT", "Logo"};
const char *extensions[] = {"bas", "pilot", "logo"};
const char *samples[] = {"10 REM Welcome to Time Warp 2000\r\n20 FOR I = 1 TO 5\r\n30 PRINT I; "
                         "\"squared =\"; I*I\r\n40 NEXT I\r\n50 END\r\n",
                         "R: Welcome to Time Warp 2000\r\nT: What is your name?\r\nA: NAME\r\nT: "
                         "Hello *NAME*!\r\nEND\r\n",
                         "; Draw a square\r\nCLEARSCREEN\r\nREPEAT 4 [FD 80 RT 90]\r\n"};
std::string windowText(HWND w) {
    int n = GetWindowTextLengthA(w);
    std::vector<char> b(n + 1);
    GetWindowTextA(w, &b[0], n + 1);
    return &b[0];
}
int selectedLanguage() {
    int n = (int)SendMessage(language, CB_GETCURSEL, 0, 0);
    return n >= 0 && n <= 2 ? n : 0;
}
void setStatus(const char *s) { SetWindowTextA(status, s); }
void title() {
    std::string name = path.empty() ? "Untitled"
                                    : path.substr(path.find_last_of("\\/") == std::string::npos
                                                      ? 0
                                                      : path.find_last_of("\\/") + 1);
    name += (dirty ? " *" : "");
    name += " - Time Warp 2000";
    SetWindowTextA(mainWindow, name.c_str());
}
void append(const std::string &s) {
    std::string text = s;
    text += "\r\n";
    int end = GetWindowTextLengthA(output);
    if (end > 240000) {
        SendMessage(output, EM_SETSEL, 0, 120000);
        SendMessageA(output, EM_REPLACESEL, FALSE, (LPARAM) "");
        end = GetWindowTextLengthA(output);
    }
    SendMessage(output, EM_SETSEL, end, end);
    SendMessageA(output, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
    SendMessage(output, EM_SCROLLCARET, 0, 0);
}
bool dialog(bool save, std::string &filename) {
    char file[MAX_PATH] = {0};
    if (save && !path.empty())
        lstrcpynA(file, path.c_str(), MAX_PATH);
    OPENFILENAMEA d;
    ZeroMemory(&d, sizeof(d));
    d.lStructSize = sizeof(d);
    d.hwndOwner = mainWindow;
    d.lpstrFilter =
        "Time Warp programs\0*.bas;*.pilot;*.logo\0BASIC\0*.bas\0PILOT\0*.pilot\0Logo\0*.logo\0All "
        "files\0*.*\0";
    d.lpstrFile = file;
    d.nMaxFile = MAX_PATH;
    d.nFilterIndex = 1;
    d.lpstrDefExt = extensions[selectedLanguage()];
    d.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
              (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? GetSaveFileNameA(&d) : GetOpenFileNameA(&d)))
        return false;
    filename = file;
    return true;
}
void error(const char *s) { MessageBoxA(mainWindow, s, "Time Warp 2000", MB_OK | MB_ICONERROR); }
bool saveFile(bool as) {
    std::string target = path;
    if ((as || target.empty()) && !dialog(true, target))
        return false;
    std::string code = windowText(editor);
    // Write a sibling temporary file, then replace the destination atomically.
    char temp[MAX_PATH];
    size_t slash = target.find_last_of("\\/");
    std::string dir = slash == std::string::npos ? "." : target.substr(0, slash + 1);
    if (!GetTempFileNameA(dir.c_str(), "TW", 0, temp)) {
        error("Cannot create temporary file.");
        return false;
    }
    std::ofstream f(temp, std::ios::binary);
    f.write(code.c_str(), (std::streamsize)code.size());
    f.close();
    if (!f ||
        !MoveFileExA(temp, target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA(temp);
        error("Cannot save program.");
        return false;
    }
    path = target;
    dirty = false;
    title();
    setStatus("Saved");
    return true;
}
bool confirmDiscard() {
    if (!dirty)
        return true;
    int r = MessageBoxA(mainWindow, "Save changes to the current program?", "Time Warp 2000",
                        MB_YESNOCANCEL | MB_ICONQUESTION);
    return r == IDNO || (r == IDYES && saveFile(false));
}
void replaceCode(const std::string &s) {
    loading = true;
    SetWindowTextA(editor, s.c_str());
    loading = false;
    SendMessage(editor, EM_EMPTYUNDOBUFFER, 0, 0);
    dirty = false;
    title();
}
void newFile() {
    if (!confirmDiscard())
        return;
    path.clear();
    replaceCode("");
    SetFocus(editor);
    setStatus("Ready");
}
void openFile() {
    if (!confirmDiscard())
        return;
    std::string p;
    if (!dialog(false, p))
        return;
    std::ifstream f(p.c_str(), std::ios::binary);
    f.seekg(0, std::ios::end);
    std::streamoff len = f.tellg();
    if (!f || len < 0 || len > 262144) {
        error("Cannot read program (limit: 256 KiB).");
        return;
    }
    f.seekg(0, std::ios::beg);
    std::vector<char> b((size_t)len + 1);
    if (len)
        f.read(&b[0], (std::streamsize)len);
    if (!f) {
        error("Cannot read program.");
        return;
    }
    std::string source(&b[0], (size_t)len), text;
    if (source.find('\0') != std::string::npos) {
        error("Program contains binary data.");
        return;
    }
    for (size_t i = 0; i < source.size(); ++i) {
        if (source[i] == '\n' && (i == 0 || source[i - 1] != '\r'))
            text += '\r';
        text += source[i];
    }
    if (text.size() > 262144) {
        error("Program exceeds editor limit after newline conversion.");
        return;
    }
    path = p;
    size_t dot = p.find_last_of('.');
    if (dot != std::string::npos)
        for (int i = 0; i < 3; ++i)
            if (lstrcmpiA(p.substr(dot + 1).c_str(), extensions[i]) == 0)
                SendMessage(language, CB_SETCURSEL, i, 0);
    replaceCode(text);
    setStatus("Opened");
}
struct InputData {
    std::string prompt, answer;
};
INT_PTR CALLBACK inputProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        SetWindowLongA(w, DWL_USER, (LONG)lp);
        InputData *data = (InputData *)lp;
        SetDlgItemTextA(w, IDC_PROMPT, data->prompt.c_str());
        SendDlgItemMessage(w, IDC_ANSWER, EM_LIMITTEXT, 1024, 0);
        return TRUE;
    }
    if (msg == WM_COMMAND) {
        if (LOWORD(wp) == IDOK) {
            InputData *data = (InputData *)GetWindowLongA(w, DWL_USER);
            data->answer = windowText(GetDlgItem(w, IDC_ANSWER));
            EndDialog(w, IDOK);
            return TRUE;
        }
        if (LOWORD(wp) == IDCANCEL) {
            EndDialog(w, IDCANCEL);
            return TRUE;
        }
    }
    return FALSE;
}
struct GuiHost : tw::Host {
    void print(const std::string &s) { append(s); }
    bool input(const std::string &prompt, std::string &s) {
        InputData d;
        d.prompt = prompt;
        if (DialogBoxParamA(instance, MAKEINTRESOURCEA(ID_INPUT), mainWindow, inputProc,
                            (LPARAM)&d) != IDOK)
            return false;
        s = d.answer;
        return true;
    }
    bool stopped() {
        MSG m;
        while (PeekMessage(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) {
                stop = true;
                PostQuitMessage((int)m.wParam);
                break;
            }
            if (m.message == WM_KEYDOWN && m.wParam == VK_F5 && GetKeyState(VK_SHIFT) < 0) {
                stop = true;
                continue;
            }
            TranslateMessage(&m);
            DispatchMessage(&m);
        }
        return stop;
    }
};
void run() {
    if (running)
        return;
    running = true;
    stop = false;
    drawing.clear();
    InvalidateRect(canvas, 0, TRUE);
    SetWindowTextA(output, "");
    setStatus("Running...");
    EnableWindow(editor, FALSE);
    EnableWindow(language, FALSE);
    for (int i = 0; i < 4; ++i)
        EnableWindow(buttons[i], FALSE);
    EnableWindow(buttons[4], TRUE);
    std::string code = windowText(editor);
    GuiHost host;
    tw::Result r = tw::run((tw::Language)selectedLanguage(), code, host);
    drawing.swap(r.drawing);
    append(r.ok ? "Program completed." : r.error);
    InvalidateRect(canvas, 0, TRUE);
    running = false;
    EnableWindow(editor, TRUE);
    EnableWindow(language, TRUE);
    for (int i = 0; i < 4; ++i)
        EnableWindow(buttons[i], TRUE);
    EnableWindow(buttons[4], FALSE);
    setStatus(r.ok ? "Ready" : (stop ? "Stopped" : "Error"));
}
HWND child(const char *klass, const char *text, DWORD style, DWORD ex, int id) {
    return CreateWindowExA(ex, klass, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0, mainWindow,
                           (HMENU)id, instance, 0);
}
void layout(int w, int h) {
    if (w < 100 || h < 100)
        return;
    int left = (w - 24) * 57 / 100, right = w - left - 24, x = left + 16;
    for (int i = 0; i < 5; ++i)
        MoveWindow(buttons[i], 8 + i * 64, 7, 60, 24, TRUE);
    MoveWindow(language, 340, 7, 110, 100, TRUE);
    MoveWindow(editor, 8, 40, left, h - 68, TRUE);
    int area = h - 68, top = area * 62 / 100;
    MoveWindow(canvas, x, 40, right, top, TRUE);
    MoveWindow(output, x, 48 + top, right, area - top - 8, TRUE);
    MoveWindow(status, 8, h - 23, w - 16, 20, TRUE);
}
void makeMenu() {
    menu = CreateMenu();
    HMENU f = CreatePopupMenu(), e = CreatePopupMenu(), r = CreatePopupMenu(),
          h = CreatePopupMenu();
    AppendMenuA(f, MF_STRING, ID_NEW, "&New\tCtrl+N");
    AppendMenuA(f, MF_STRING, ID_OPEN, "&Open...\tCtrl+O");
    AppendMenuA(f, MF_STRING, ID_SAVE, "&Save\tCtrl+S");
    AppendMenuA(f, MF_STRING, ID_SAVEAS, "Save &As...");
    AppendMenuA(f, MF_SEPARATOR, 0, 0);
    AppendMenuA(f, MF_STRING, ID_EXIT, "E&xit");
    AppendMenuA(e, MF_STRING, ID_UNDO, "&Undo");
    AppendMenuA(e, MF_SEPARATOR, 0, 0);
    AppendMenuA(e, MF_STRING, ID_CUT, "Cu&t");
    AppendMenuA(e, MF_STRING, ID_COPY, "&Copy");
    AppendMenuA(e, MF_STRING, ID_PASTE, "&Paste");
    AppendMenuA(r, MF_STRING, ID_RUN, "&Run\tF5");
    AppendMenuA(r, MF_STRING, ID_STOP, "&Stop\tShift+F5");
    AppendMenuA(r, MF_STRING, ID_CLEAR, "&Clear output and graphics");
    AppendMenuA(h, MF_STRING, ID_ABOUT, "&About");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)f, "&File");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)e, "&Edit");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)r, "&Run");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)h, "&Help");
    SetMenu(mainWindow, menu);
}
LRESULT CALLBACK canvasProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT r;
        GetClientRect(w, &r);
        FillRect(dc, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
        int cx = (r.right - r.left) / 2, cy = (r.bottom - r.top) / 2;
        for (size_t i = 0; i < drawing.size(); ++i) {
            const tw::Line &l = drawing[i];
            unsigned long c = l.color;
            HPEN pen = CreatePen(PS_SOLID, 1, RGB((c >> 16) & 255, (c >> 8) & 255, c & 255));
            if (!pen)
                continue;
            HGDIOBJ old = SelectObject(dc, pen);
            MoveToEx(dc, cx + (int)l.x1, cy + (int)l.y1, 0);
            LineTo(dc, cx + (int)l.x2, cy + (int)l.y2);
            SelectObject(dc, old);
            DeleteObject(pen);
        }
        EndPaint(w, &ps);
        return 0;
    }
    return DefWindowProcA(w, msg, wp, lp);
}
LRESULT CALLBACK mainProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        mainWindow = w;
        makeMenu();
        const char *labels[] = {"New", "Open", "Save", "Run", "Stop"};
        int ids[] = {ID_NEW, ID_OPEN, ID_SAVE, ID_RUN, ID_STOP};
        for (int i = 0; i < 5; ++i)
            buttons[i] = child("BUTTON", labels[i], BS_PUSHBUTTON, 0, ids[i]);
        EnableWindow(buttons[4], FALSE);
        language = child("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 0, ID_LANG);
        for (int i = 0; i < 3; ++i)
            SendMessageA(language, CB_ADDSTRING, 0, (LPARAM)names[i]);
        SendMessage(language, CB_SETCURSEL, 0, 0);
        editor = child("EDIT", "",
                       ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_VSCROLL | WS_HSCROLL |
                           WS_TABSTOP,
                       WS_EX_CLIENTEDGE, ID_EDITOR);
        output = child("EDIT", "", ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
                       WS_EX_CLIENTEDGE, 0);
        canvas = child("TW2000Canvas", "", 0, WS_EX_CLIENTEDGE, 0);
        status = child("STATIC", "Ready", SS_LEFT, WS_EX_STATICEDGE, 0);
        fixedFont = CreateFontA(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                FIXED_PITCH | FF_MODERN, "Courier New");
        SendMessage(editor, WM_SETFONT, (WPARAM)fixedFont, TRUE);
        SendMessage(output, WM_SETFONT, (WPARAM)fixedFont, TRUE);
        SendMessage(editor, EM_LIMITTEXT, 262144, 0);
        SendMessage(output, EM_LIMITTEXT, 262144, 0);
        replaceCode(samples[0]);
        return 0;
    }
    case WM_SIZE:
        layout(LOWORD(lp), HIWORD(lp));
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = 550;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = 350;
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == ID_STOP) {
            stop = true;
            return 0;
        }
        if (running)
            return 0;
        if (id == ID_EDITOR && HIWORD(wp) == EN_CHANGE && !loading) {
            dirty = true;
            title();
            return 0;
        }
        switch (id) {
        case ID_NEW:
            newFile();
            break;
        case ID_OPEN:
            openFile();
            break;
        case ID_SAVE:
            saveFile(false);
            break;
        case ID_SAVEAS:
            saveFile(true);
            break;
        case ID_EXIT:
            SendMessage(w, WM_CLOSE, 0, 0);
            break;
        case ID_UNDO:
            SendMessage(editor, WM_UNDO, 0, 0);
            break;
        case ID_CUT:
            SendMessage(editor, WM_CUT, 0, 0);
            break;
        case ID_COPY:
            SendMessage(editor, WM_COPY, 0, 0);
            break;
        case ID_PASTE:
            SendMessage(editor, WM_PASTE, 0, 0);
            break;
        case ID_RUN:
            run();
            break;
        case ID_CLEAR:
            drawing.clear();
            InvalidateRect(canvas, 0, TRUE);
            SetWindowTextA(output, "");
            break;
        case ID_ABOUT:
            MessageBoxA(w,
                        "Time Warp 2000\nNative Windows 2000 edition\nDevelopment preview "
                        "0.1\nBASIC, PILOT and Logo",
                        "About", MB_OK | MB_ICONINFORMATION);
            break;
        }
        return 0;
    }
    case WM_CLOSE:
        if (running) {
            stop = true;
            return 0;
        }
        if (confirmDiscard())
            DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        if (fixedFont)
            DeleteObject(fixedFont);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(w, msg, wp, lp);
}
} // namespace
int WINAPI WinMain(HINSTANCE h, HINSTANCE, LPSTR, int show) {
    instance = h;
    WNDCLASSA c;
    ZeroMemory(&c, sizeof(c));
    c.hInstance = h;
    c.hCursor = LoadCursor(0, IDC_ARROW);
    c.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    c.lpfnWndProc = canvasProc;
    c.lpszClassName = "TW2000Canvas";
    if (!RegisterClassA(&c))
        return 1;
    c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    c.lpfnWndProc = mainProc;
    c.lpszClassName = "TW2000Main";
    c.hIcon = LoadIcon(0, IDI_APPLICATION);
    if (!RegisterClassA(&c))
        return 1;
    HWND w = CreateWindowA("TW2000Main", "Time Warp 2000", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                           CW_USEDEFAULT, 780, 540, 0, 0, h, 0);
    if (!w)
        return 1;
    ACCEL keys[] = {{FVIRTKEY | FCONTROL, 'N', ID_NEW},
                    {FVIRTKEY | FCONTROL, 'O', ID_OPEN},
                    {FVIRTKEY | FCONTROL, 'S', ID_SAVE},
                    {FVIRTKEY, VK_F5, ID_RUN},
                    {FVIRTKEY | FSHIFT, VK_F5, ID_STOP}};
    HACCEL accelerators = CreateAcceleratorTableA(keys, sizeof(keys) / sizeof(keys[0]));
    ShowWindow(w, show);
    UpdateWindow(w);
    SetFocus(editor);
    MSG m;
    int result;
    while ((result = GetMessage(&m, 0, 0, 0)) > 0) {
        if (!TranslateAccelerator(w, accelerators, &m)) {
            TranslateMessage(&m);
            DispatchMessage(&m);
        }
    }
    DestroyAcceleratorTable(accelerators);
    return result < 0 ? 1 : (int)m.wParam;
}
