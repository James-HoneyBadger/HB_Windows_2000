#include "win32_min.h"

#define ROOT "C:\\HBDEV"
#define TEMP ROOT "\\HBUPLOAD.TMP"
#define MAX_FILE (8UL * 1024 * 1024)
#define CHUNK 512
static HANDLE serial, upload = INVALID_HANDLE_VALUE, child = 0;
static DWORD expected, written;
static char destination[260];
static char line[1400], reply[1100];
static unsigned char bytes[CHUNK];

static unsigned length(const char *s) {
    unsigned n = 0;
    while (s[n])
        ++n;
    return n;
}
static void zero(void *p, unsigned n) {
    unsigned char *b = (unsigned char *)p;
    while (n--)
        *b++ = 0;
}
static void copy(char *d, const char *s) {
    while ((*d++ = *s++) != 0) {
    }
}
static int equal(const char *a, const char *b) {
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}
static char uppercase(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static void send(const char *s) {
    DWORD n, left = length(s);
    while (left) {
        if (!WriteFile(serial, s, left, &n, 0) || !n)
            return;
        s += n;
        left -= n;
    }
}
static void answer(const char *s) {
    send(s);
    send("\r\n");
}
static void console(const char *s) {
    DWORD n;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), s, length(s), &n, 0);
}
static char *word(char **p) {
    char *s = *p;
    while (*s == ' ')
        ++s;
    *p = s;
    while (**p && **p != ' ')
        ++*p;
    if (**p) {
        **p = 0;
        ++*p;
    }
    return s;
}
static int decimal(const char *s, DWORD *n) {
    DWORD v = 0;
    if (!*s)
        return 0;
    while (*s) {
        if (*s < '0' || *s > '9' || v > (MAX_FILE / 10))
            return 0;
        v = v * 10 + (*s++ - '0');
    }
    if (v > MAX_FILE)
        return 0;
    *n = v;
    return 1;
}
static int hex(char c) {
    c = uppercase(c);
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}
static int reserved(const char *s) {
    char b[16];
    unsigned i = 0;
    while (s[i] && s[i] != '.' && i < 15) {
        b[i] = uppercase(s[i]);
        ++i;
    }
    b[i] = 0;
    if (equal(b, "CON") || equal(b, "PRN") || equal(b, "AUX") || equal(b, "NUL") ||
        equal(b, "HBUPLOAD"))
        return 1;
    return i == 4 &&
           ((b[0] == 'C' && b[1] == 'O' && b[2] == 'M') ||
            (b[0] == 'L' && b[1] == 'P' && b[2] == 'T')) &&
           b[3] >= '0' && b[3] <= '9';
}
/* Only relative ASCII paths below a real, non-reparse workspace.
   The guest user must not concurrently replace directories with junctions. */
static int safe_path(const char *s, char *out, int mkdirs) {
    char segment[128];
    unsigned i = 0, j = length(ROOT), k = 0;
    DWORD a;
    copy(out, ROOT);
    a = GetFileAttributesA(ROOT);
    if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY) ||
        (a & FILE_ATTRIBUTE_REPARSE_POINT))
        return 0;
    if (!*s || length(s) > 220)
        return 0;
    for (;;) {
        char c = s[i++];
        if (c == '/' || !c) {
            if (!k || segment[k - 1] == '.' || segment[0] == '.')
                return 0;
            segment[k] = 0;
            if (reserved(segment))
                return 0;
            out[j++] = '\\';
            copy(out + j, segment);
            j += k;
            k = 0;
            a = GetFileAttributesA(out);
            if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT))
                return 0;
            if (!c)
                return a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY);
            if (a == INVALID_FILE_ATTRIBUTES && mkdirs) {
                if (!CreateDirectoryA(out, 0))
                    return 0;
                a = GetFileAttributesA(out);
            }
            if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY) ||
                (a & FILE_ATTRIBUTE_REPARSE_POINT))
                return 0;
        } else {
            if (k >= sizeof(segment) - 1)
                return 0;
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '_' || c == '-' || c == '.'))
                return 0;
            segment[k++] = c;
        }
    }
}
static void abort_upload(void) {
    if (upload != INVALID_HANDLE_VALUE) {
        CloseHandle(upload);
        upload = INVALID_HANDLE_VALUE;
        DeleteFileA(TEMP);
    }
}
static void put(char *p) {
    char *name = word(&p), *size = word(&p);
    if (upload != INVALID_HANDLE_VALUE) {
        answer("ERR upload active");
        return;
    }
    if (*p || !decimal(size, &expected) || !safe_path(name, destination, 1)) {
        answer("ERR path or size");
        return;
    }
    upload = CreateFileA(TEMP, GENERIC_WRITE, 0, 0, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, 0);
    if (upload == INVALID_HANDLE_VALUE) {
        answer("ERR temporary file exists or unavailable");
        return;
    }
    written = 0;
    answer("OK");
}
static void data(const char *s) {
    unsigned n = length(s), i;
    DWORD count;
    if (upload == INVALID_HANDLE_VALUE) {
        answer("ERR no upload");
        return;
    }
    if (!n || n % 2 || n > CHUNK * 2 || written + n / 2 > expected) {
        abort_upload();
        answer("ERR data length");
        return;
    }
    for (i = 0; i < n; i += 2) {
        int a = hex(s[i]), b = hex(s[i + 1]);
        if (a < 0 || b < 0) {
            abort_upload();
            answer("ERR hex");
            return;
        }
        bytes[i / 2] = (unsigned char)(a * 16 + b);
    }
    if (!WriteFile(upload, bytes, n / 2, &count, 0) || count != n / 2) {
        abort_upload();
        answer("ERR write");
        return;
    }
    written += count;
    answer("OK");
}
static void finish(void) {
    if (upload == INVALID_HANDLE_VALUE) {
        answer("ERR no upload");
        return;
    }
    if (written != expected || !FlushFileBuffers(upload)) {
        abort_upload();
        answer("ERR incomplete upload");
        return;
    }
    CloseHandle(upload);
    upload = INVALID_HANDLE_VALUE;
    if (!MoveFileExA(TEMP, destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA(TEMP);
        answer("ERR replace");
        return;
    }
    answer("OK");
}
static void get(char *p) {
    static const char digits[] = "0123456789ABCDEF";
    char path[260], *name = word(&p), *off = word(&p);
    DWORD offset, n, i;
    HANDLE f;
    if (*p || !decimal(off, &offset) || !safe_path(name, path, 0)) {
        answer("ERR path or offset");
        return;
    }
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                    0);
    if (f == INVALID_HANDLE_VALUE) {
        answer("ERR open");
        return;
    }
    if (SetFilePointer(f, (LONG)offset, 0, FILE_BEGIN) == 0xffffffffUL ||
        !ReadFile(f, bytes, CHUNK, &n, 0)) {
        CloseHandle(f);
        answer("ERR read");
        return;
    }
    CloseHandle(f);
    if (!n) {
        answer("EOF");
        return;
    }
    copy(reply, "DATA ");
    for (i = 0; i < n; ++i) {
        reply[5 + 2 * i] = digits[bytes[i] >> 4];
        reply[6 + 2 * i] = digits[bytes[i] & 15];
    }
    reply[5 + 2 * n] = 0;
    answer(reply);
}
static void status(void) {
    DWORD code;
    char num[16];
    unsigned i = 0, j;
    if (!child) {
        answer("IDLE");
        return;
    }
    if (WaitForSingleObject(child, 0) == WAIT_TIMEOUT) {
        answer("BUSY");
        return;
    }
    if (!GetExitCodeProcess(child, &code)) {
        answer("ERR exit status");
        return;
    }
    CloseHandle(child);
    child = 0;
    do {
        num[i++] = (char)('0' + code % 10);
        code /= 10;
    } while (code);
    copy(reply, "EXIT ");
    for (j = 0; j < i; ++j)
        reply[5 + j] = num[i - j - 1];
    reply[5 + i] = 0;
    answer(reply);
}
static void run(const char *which) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa;
    HANDLE log, in;
    char cmd[256];
    char path[260];
    const char *script;
    if (child) {
        answer("ERR collect STATUS first");
        return;
    }
    if (upload != INVALID_HANDLE_VALUE) {
        answer("ERR upload active");
        return;
    }
    if (equal(which, "BUILD"))
        script = "build-vc6.bat";
    else if (equal(which, "TEST"))
        script = "test-vc6.bat";
    else {
        answer("ERR expected BUILD or TEST");
        return;
    }
    if (!safe_path(script, path, 0) || GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        answer("ERR missing script");
        return;
    }
    if (!safe_path("hb-build.log", path, 0)) {
        answer("ERR log path");
        return;
    }
    zero(&si, sizeof(si));
    zero(&pi, sizeof(pi));
    si.cb = sizeof(si);
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = 0;
    sa.bInheritHandle = 1;
    log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                      FILE_ATTRIBUTE_NORMAL, 0);
    in = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING,
                     FILE_ATTRIBUTE_NORMAL, 0);
    if (log == INVALID_HANDLE_VALUE || in == INVALID_HANDLE_VALUE) {
        if (log != INVALID_HANDLE_VALUE)
            CloseHandle(log);
        if (in != INVALID_HANDLE_VALUE)
            CloseHandle(in);
        answer("ERR log handles");
        return;
    }
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = log;
    si.hStdError = log;
    si.hStdInput = in;
    /* Only the two project build scripts are executable through this protocol. */
    copy(cmd, "C:\\WINNT\\system32\\cmd.exe /d /c ");
    copy(cmd + length(cmd), script);
    if (!CreateProcessA("C:\\WINNT\\system32\\cmd.exe", cmd, 0, 0, 1, CREATE_NO_WINDOW, 0, ROOT,
                        &si, &pi)) {
        CloseHandle(log);
        CloseHandle(in);
        answer("ERR launch compiler");
        return;
    }
    CloseHandle(log);
    CloseHandle(in);
    CloseHandle(pi.hThread);
    child = pi.hProcess;
    answer("OK");
}
static void launch(void) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char path[260], cmd[260];
    if (child || upload != INVALID_HANDLE_VALUE) {
        answer("ERR busy");
        return;
    }
    if (!safe_path("build/TimeWarp2000.exe", path, 0)) {
        answer("ERR executable path");
        return;
    }
    zero(&si, sizeof(si));
    zero(&pi, sizeof(pi));
    si.cb = sizeof(si);
    copy(cmd, path);
    if (!CreateProcessA(path, cmd, 0, 0, 0, 0, 0, ROOT, &si, &pi)) {
        answer("ERR launch");
        return;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    answer("OK");
}
static int dispatch(char *s) {
    char *p = s, *op = word(&p);
    if (equal(op, "PING") && !*p)
        answer("HBGA/1");
    else if (equal(op, "PUT")) {
        if (child)
            answer("ERR busy");
        else
            put(p);
    } else if (equal(op, "DATA"))
        data(p);
    else if (equal(op, "END") && !*p)
        finish();
    else if (equal(op, "ABORT") && !*p) {
        abort_upload();
        answer("OK");
    } else if (equal(op, "GET"))
        get(p);
    else if (equal(op, "RUN"))
        run(p);
    else if (equal(op, "STATUS") && !*p)
        status();
    else if (equal(op, "LAUNCH") && !*p)
        launch();
    else if (equal(op, "QUIT") && !*p) {
        if (child) {
            answer("ERR build active");
            return 1;
        }
        abort_upload();
        answer("OK");
        return 0;
    } else
        answer("ERR command");
    return 1;
}
static int agent(void) {
    DCB d;
    COMMTIMEOUTS t;
    DWORD n;
    unsigned pos = 0;
    int overflow = 0;
    char c;
    CreateDirectoryA(ROOT, 0);
    serial = CreateFileA("\\\\.\\COM1", GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, 0, 0);
    if (serial == INVALID_HANDLE_VALUE) {
        console("Cannot open COM1.\r\n");
        return 1;
    }
    zero(&d, sizeof(d));
    d.DCBlength = sizeof(d);
    if (!GetCommState(serial, &d)) {
        CloseHandle(serial);
        return 1;
    }
    d.BaudRate = 115200;
#ifdef HB_FREESTANDING
    d.flags = 1;
#else
    d.fBinary = 1;
    d.fParity = 0;
    d.fOutxCtsFlow = 0;
    d.fOutxDsrFlow = 0;
    d.fDtrControl = 0;
    d.fDsrSensitivity = 0;
    d.fOutX = 0;
    d.fInX = 0;
    d.fErrorChar = 0;
    d.fNull = 0;
    d.fRtsControl = 0;
    d.fAbortOnError = 0;
#endif
    d.ByteSize = 8;
    d.Parity = 0;
    d.StopBits = 0;
    zero(&t, sizeof(t));
    t.ReadIntervalTimeout = 0xffffffffUL;
    t.ReadTotalTimeoutConstant = 100;
    t.WriteTotalTimeoutConstant = 5000;
    if (!SetCommState(serial, &d) || !SetCommTimeouts(serial, &t)) {
        CloseHandle(serial);
        return 1;
    }
    console("HB Guest Agent: COM1, C:\\HBDEV. Ctrl+C to exit.\r\n");
    while (ReadFile(serial, &c, 1, &n, 0)) {
        if (!n) {
            Sleep(10);
            continue;
        }
        if (c == '\r')
            continue;
        if (c == '\n') {
            if (overflow)
                answer("ERR line too long");
            else {
                line[pos] = 0;
                if (!dispatch(line))
                    break;
            }
            pos = 0;
            overflow = 0;
        } else if (pos < sizeof(line) - 1 && c >= 32 && c <= 126)
            line[pos++] = c;
        else
            overflow = 1;
    }
    abort_upload();
    CloseHandle(serial);
    return 0;
}
#ifdef HB_FREESTANDING
void __cdecl mainCRTStartup(void) { ExitProcess(agent()); }
#else
int main(void) { return agent(); }
#endif
