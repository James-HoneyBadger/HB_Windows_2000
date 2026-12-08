/* Win32 x86 ABI declarations for a freestanding Windows 2000 build.
   Use the platform SDK instead when compiling with Visual C++ 6. */
#ifndef HB_WIN32_MIN_H
#define HB_WIN32_MIN_H
#ifdef HB_FREESTANDING
typedef unsigned long DWORD;
typedef long LONG;
typedef int BOOL;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef char CHAR;
typedef void *HANDLE;
typedef void *LPVOID;
typedef const char *LPCSTR;
typedef char *LPSTR;
#define WINAPI __stdcall
#define API __declspec(dllimport)
#define NULL ((void *)0)
#define INVALID_HANDLE_VALUE ((HANDLE) - 1)
#define GENERIC_READ 0x80000000UL
#define GENERIC_WRITE 0x40000000UL
#define FILE_SHARE_READ 1
#define OPEN_EXISTING 3
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_REPARSE_POINT 0x400
#define INVALID_FILE_ATTRIBUTES 0xffffffffUL
#define MOVEFILE_REPLACE_EXISTING 1
#define MOVEFILE_WRITE_THROUGH 8
#define FILE_BEGIN 0
#define STD_OUTPUT_HANDLE ((DWORD) - 11)
#define STARTF_USESTDHANDLES 0x100
#define CREATE_NO_WINDOW 0x08000000
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define INFINITE 0xffffffffUL
typedef struct {
    DWORD DCBlength, BaudRate, flags;
    WORD wReserved, XonLim, XoffLim;
    BYTE ByteSize, Parity, StopBits;
    CHAR XonChar, XoffChar, ErrorChar, EofChar, EvtChar;
    WORD wReserved1;
} DCB;
typedef struct {
    DWORD ReadIntervalTimeout, ReadTotalTimeoutMultiplier, ReadTotalTimeoutConstant,
        WriteTotalTimeoutMultiplier, WriteTotalTimeoutConstant;
} COMMTIMEOUTS;
typedef struct {
    DWORD nLength;
    LPVOID lpSecurityDescriptor;
    BOOL bInheritHandle;
} SECURITY_ATTRIBUTES;
typedef struct {
    DWORD cb;
    LPSTR lpReserved, lpDesktop, lpTitle;
    DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
    WORD wShowWindow, cbReserved2;
    BYTE *lpReserved2;
    HANDLE hStdInput, hStdOutput, hStdError;
} STARTUPINFOA;
typedef struct {
    HANDLE hProcess, hThread;
    DWORD dwProcessId, dwThreadId;
} PROCESS_INFORMATION;
API HANDLE WINAPI CreateFileA(LPCSTR, DWORD, DWORD, SECURITY_ATTRIBUTES *, DWORD, DWORD, HANDLE);
API BOOL WINAPI ReadFile(HANDLE, LPVOID, DWORD, DWORD *, LPVOID);
API BOOL WINAPI WriteFile(HANDLE, const void *, DWORD, DWORD *, LPVOID);
API BOOL WINAPI CloseHandle(HANDLE);
API BOOL WINAPI GetCommState(HANDLE, DCB *);
API BOOL WINAPI SetCommState(HANDLE, DCB *);
API BOOL WINAPI SetCommTimeouts(HANDLE, COMMTIMEOUTS *);
API HANDLE WINAPI GetStdHandle(DWORD);
API BOOL WINAPI CreateDirectoryA(LPCSTR, LPVOID);
API DWORD WINAPI GetFileAttributesA(LPCSTR);
API BOOL WINAPI DeleteFileA(LPCSTR);
API BOOL WINAPI MoveFileExA(LPCSTR, LPCSTR, DWORD);
API DWORD WINAPI SetFilePointer(HANDLE, LONG, LONG *, DWORD);
API BOOL WINAPI FlushFileBuffers(HANDLE);
API BOOL WINAPI CreateProcessA(LPCSTR, LPSTR, LPVOID, LPVOID, BOOL, DWORD, LPVOID, LPCSTR,
                               STARTUPINFOA *, PROCESS_INFORMATION *);
API DWORD WINAPI WaitForSingleObject(HANDLE, DWORD);
API BOOL WINAPI GetExitCodeProcess(HANDLE, DWORD *);
API DWORD WINAPI GetLastError(void);
API void WINAPI Sleep(DWORD);
API void WINAPI ExitProcess(DWORD);
#else
#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0500
#define _WIN32_WINNT 0x0500
#include <windows.h>
#endif
#endif
