// Minimal Win32 type and constant layer for the Linux port. The 32-bit widths of LONG, DWORD
// and the structures below match Win32 and x64 builds, because saves and network packets
// store them.
#pragma once

#include "ms_compat.h"
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <wctype.h>
#include <limits.h>

#ifdef __cplusplus
extern "C++" {
#endif

typedef void VOID;
typedef void * PVOID, * LPVOID;
typedef const void * LPCVOID;
typedef int BOOL, INT, * LPBOOL;
typedef unsigned int UINT, ULONG, DWORD, * LPDWORD, * PDWORD, DWORD32;
typedef int LONG, INT32;
typedef short SHORT;
typedef unsigned short WORD, USHORT, * LPWORD;
typedef wchar_t WCHAR;
typedef unsigned char BYTE, UCHAR, * LPBYTE;
typedef char CHAR, TCHAR;
typedef char * LPSTR, * PSTR, * LPTSTR;
typedef const char * LPCSTR, * LPCTSTR;
typedef WCHAR * LPWSTR;
typedef const WCHAR * LPCWSTR;
typedef float FLOAT;
typedef int64_t LONGLONG, INT64;
typedef uint64_t ULONGLONG, UINT64, DWORD64;
typedef intptr_t INT_PTR, LONG_PTR;
typedef uintptr_t UINT_PTR, ULONG_PTR, DWORD_PTR, SIZE_T;
typedef UINT_PTR WPARAM;
typedef LONG_PTR LPARAM, LRESULT;
typedef long HRESULT_T;
typedef int HRESULT;
typedef WORD ATOM;
typedef DWORD COLORREF;

typedef void * HANDLE;
typedef HANDLE HWND, HINSTANCE, HMODULE, HDC, HBITMAP, HICON, HCURSOR, HBRUSH, HFONT, HMENU, HKEY,
	HPALETTE, HGLOBAL, HRSRC, HRGN, HPEN, HGDIOBJ, HHOOK, HMONITOR, HLOCAL, HACCEL;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef NULL
#define NULL 0
#endif

#define CALLBACK
#define WINAPI
#define APIENTRY
#define PASCAL
#define FAR
#define NEAR
#define CONST const
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define LOWORD(l) ((WORD)((DWORD_PTR)(l) & 0xffff))
#define HIWORD(l) ((WORD)(((DWORD_PTR)(l) >> 16) & 0xffff))
#define LOBYTE(w) ((BYTE)((DWORD_PTR)(w) & 0xff))
#define HIBYTE(w) ((BYTE)(((DWORD_PTR)(w) >> 8) & 0xff))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#define UNREFERENCED_PARAMETER(p) ((void)(p))

#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define S_OK ((HRESULT)0)
#define S_FALSE ((HRESULT)1)
#define E_FAIL ((HRESULT)0x80004005)
#define E_NOTIMPL ((HRESULT)0x80004001)
#define E_OUTOFMEMORY ((HRESULT)0x8007000E)
#define E_INVALIDARG ((HRESULT)0x80070057)

#define INFINITE 0xFFFFFFFFu
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define WAIT_FAILED 0xFFFFFFFFu

#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define TRUNCATE_EXISTING 5
#define FILE_ATTRIBUTE_READONLY 0x1
#define FILE_ATTRIBUTE_HIDDEN 0x2
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_FILE_SIZE 0xFFFFFFFFu
#define INVALID_SET_FILE_POINTER 0xFFFFFFFFu
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu

typedef union _ULARGE_INTEGER { struct { DWORD LowPart; DWORD HighPart; }; ULONGLONG QuadPart; } ULARGE_INTEGER;
typedef struct tagPOINT { LONG x, y; } POINT, * LPPOINT;
typedef struct tagSIZE { LONG cx, cy; } SIZE, * LPSIZE;
typedef struct tagRECT { LONG left, top, right, bottom; } RECT, * LPRECT;
typedef struct _FILETIME { DWORD dwLowDateTime, dwHighDateTime; } FILETIME, * LPFILETIME;
typedef struct _SYSTEMTIME {
	WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME, * LPSYSTEMTIME;
typedef union _LARGE_INTEGER {
	struct { DWORD LowPart; LONG HighPart; };
	LONGLONG QuadPart;
} LARGE_INTEGER;
typedef struct _WIN32_FIND_DATAA {
	DWORD dwFileAttributes;
	FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
	DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
	CHAR cFileName[MAX_PATH];
	CHAR cAlternateFileName[14];
} WIN32_FIND_DATAA, WIN32_FIND_DATA, * LPWIN32_FIND_DATAA;
typedef struct _SECURITY_ATTRIBUTES { DWORD nLength; LPVOID lpSecurityDescriptor; BOOL bInheritHandle; } SECURITY_ATTRIBUTES, * LPSECURITY_ATTRIBUTES;
typedef struct _OVERLAPPED { ULONG_PTR Internal, InternalHigh; DWORD Offset, OffsetHigh; HANDLE hEvent; } OVERLAPPED, * LPOVERLAPPED;
typedef struct _CRITICAL_SECTION { void * opaque[8]; } CRITICAL_SECTION, * LPCRITICAL_SECTION;
typedef struct tagMSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG, * LPMSG;
typedef struct tagRGBQUAD { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
typedef struct tagPALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;

typedef struct _GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; } GUID, IID, CLSID;
typedef const GUID & REFGUID;

// Virtual-key codes the keyboard tables use.
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_CANCEL 0x03
#define VK_MBUTTON 0x04
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_CLEAR 0x0C
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SNAPSHOT 0x2C
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_LWIN 0x5B
#define VK_RWIN 0x5C
#define VK_APPS 0x5D
#define VK_NUMPAD0 0x60
#define VK_NUMPAD1 0x61
#define VK_NUMPAD2 0x62
#define VK_NUMPAD3 0x63
#define VK_NUMPAD4 0x64
#define VK_NUMPAD5 0x65
#define VK_NUMPAD6 0x66
#define VK_NUMPAD7 0x67
#define VK_NUMPAD8 0x68
#define VK_NUMPAD9 0x69
#define VK_MULTIPLY 0x6A
#define VK_ADD 0x6B
#define VK_SEPARATOR 0x6C
#define VK_SUBTRACT 0x6D
#define VK_DECIMAL 0x6E
#define VK_DIVIDE 0x6F
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_LSHIFT 0xA0
#define VK_RSHIFT 0xA1
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3
#define VK_LMENU 0xA4
#define VK_RMENU 0xA5

// Timers, files, threads and the message box, implemented in win32_compat.cpp.
DWORD timeGetTime(void);
DWORD GetTickCount(void);
void Sleep(DWORD milliseconds);
BOOL QueryPerformanceCounter(LARGE_INTEGER * value);
BOOL QueryPerformanceFrequency(LARGE_INTEGER * value);
DWORD GetLastError(void);
void SetLastError(DWORD error);

#ifdef __cplusplus
}
#endif

#include <stdarg.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#ifdef __cplusplus
extern "C++" {
#endif

#define IDOK 1
#define IDCANCEL 2
#define IDABORT 3
#define IDRETRY 4
#define IDIGNORE 5
#define IDYES 6
#define IDNO 7
#define MB_OK 0
#define MB_OKCANCEL 1
#define MB_YESNO 4
#define MB_ICONERROR 0x10
#define MB_ICONWARNING 0x30
#define MB_ICONINFORMATION 0x40
#define MB_TASKMODAL 0x2000

#define FILE_ATTRIBUTE_SYSTEM 0x4
#define FILE_ATTRIBUTE_TEMPORARY 0x100
#define MOVEFILE_REPLACE_EXISTING 1
#define ATTACH_PARENT_PROCESS ((DWORD)-1)

#define VK_XBUTTON1 0x05
#define VK_XBUTTON2 0x06
#define VK_F13 0x7C
#define VK_OEM_1 0xBA
#define VK_OEM_PLUS 0xBB
#define VK_OEM_COMMA 0xBC
#define VK_OEM_MINUS 0xBD
#define VK_OEM_PERIOD 0xBE
#define VK_OEM_2 0xBF
#define VK_OEM_3 0xC0
#define VK_OEM_4 0xDB
#define VK_OEM_5 0xDC
#define VK_OEM_6 0xDD
#define VK_OEM_7 0xDE
#define VK_OEM_8 0xDF
#define VK_OEM_102 0xE2

#define SM_CXDRAG 68
#define SM_CYDRAG 69
#define IMAGE_DOS_SIGNATURE 0x5A4D
#define IMAGE_NT_SIGNATURE 0x00004550
#define IMAGE_NT_OPTIONAL_HDR32_MAGIC 0x10b

#define GetRValue(rgb) ((BYTE)(rgb))
#define GetGValue(rgb) ((BYTE)(((WORD)(rgb)) >> 8))
#define GetBValue(rgb) ((BYTE)((rgb) >> 16))

typedef HANDLE HKL;
typedef struct tagLOGFONT { LONG lfHeight; } LOGFONT;
typedef struct tagTEXTMETRIC { LONG tmHeight, tmAscent; } TEXTMETRIC;
typedef WORD LANGID;
typedef DWORD LCID;
typedef int PROCESS_INFORMATION_CLASS;
#define _MCW_RC 0x300
#define _MCW_EM 0x1f
#define _MCW_DN 0x03000000
#define _CW_DEFAULT 0
#ifndef INADDR_BROADCAST
#define INADDR_BROADCAST 0xffffffffu
#endif

typedef struct _WIN32_FILE_ATTRIBUTE_DATA {
	DWORD dwFileAttributes; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime; DWORD nFileSizeHigh, nFileSizeLow;
} WIN32_FILE_ATTRIBUTE_DATA;
typedef struct _MEMORYSTATUS { DWORD dwLength, dwMemoryLoad; SIZE_T dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual; } MEMORYSTATUS;
typedef struct tagBITMAPINFOHEADER {
	DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage; LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER;
typedef struct tagBITMAPINFO { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; } BITMAPINFO;
typedef struct tagBITMAP { LONG bmType, bmWidth, bmHeight, bmWidthBytes; WORD bmPlanes, bmBitsPixel; LPVOID bmBits; } BITMAP;
typedef struct tagDIBSECTION { BITMAP dsBm; BITMAPINFOHEADER dsBmih; DWORD dsBitfields[3]; HANDLE dshSection; DWORD dsOffset; } DIBSECTION;
#define BI_BITFIELDS 3
#define DIB_RGB_COLORS 0

DWORD timeBeginPeriod(UINT period);
DWORD timeEndPeriod(UINT period);
ULONGLONG GetTickCount64(void);
void GetSystemTimeAsFileTime(FILETIME * ft);
void GetSystemTime(SYSTEMTIME * st);
void GetLocalTime(SYSTEMTIME * st);
BOOL FileTimeToSystemTime(const FILETIME * ft, SYSTEMTIME * st);
BOOL FileTimeToLocalFileTime(const FILETIME * ft, FILETIME * local);
BOOL SystemTimeToFileTime(const SYSTEMTIME * st, FILETIME * ft);
LONG CompareFileTime(const FILETIME * a, const FILETIME * b);

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disposition, DWORD flags, HANDLE templ);
#define CreateFile CreateFileA
BOOL ReadFile(HANDLE file, LPVOID buffer, DWORD count, LPDWORD done, LPOVERLAPPED ov);
BOOL WriteFile(HANDLE file, LPCVOID buffer, DWORD count, LPDWORD done, LPOVERLAPPED ov);
BOOL CloseHandle(HANDLE handle);
DWORD GetFileSize(HANDLE file, LPDWORD high);
DWORD SetFilePointer(HANDLE file, LONG distance, LONG * high, DWORD method);
BOOL FlushFileBuffers(HANDLE file);
DWORD GetFileAttributesA(LPCSTR name);
#define GetFileAttributes GetFileAttributesA
BOOL DeleteFileA(LPCSTR name);
#define DeleteFile DeleteFileA
BOOL CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists);
#define CopyFile CopyFileA
BOOL CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES sa);
#define CreateDirectory CreateDirectoryA
HANDLE FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATAA * data);
#define FindFirstFile FindFirstFileA
BOOL FindNextFileA(HANDLE find, WIN32_FIND_DATAA * data);
#define FindNextFile FindNextFileA
BOOL FindClose(HANDLE find);
DWORD GetModuleFileNameA(HMODULE module, LPSTR name, DWORD size);
#define GetModuleFileName GetModuleFileNameA
HMODULE GetModuleHandleA(LPCSTR name);
#define GetModuleHandle GetModuleHandleA
UINT GetWindowsDirectoryA(LPSTR buffer, UINT size);
void OutputDebugStringA(LPCSTR text);
#define OutputDebugString OutputDebugStringA
int WideCharToMultiByte(UINT page, DWORD flags, LPCWSTR wide, int wideCount, LPSTR out, int outCount, LPCSTR def, LPBOOL used);
int filelength(int fd);
int freopen_s(FILE ** stream, const char * name, const char * mode, FILE * old);
unsigned int _controlfp(unsigned int value, unsigned int mask);
void * _aligned_realloc(void * block, size_t size, size_t alignment);

// GDI calls reach only the legacy debug surface; they do nothing on Linux.
static inline HDC GetDC(HWND) { return nullptr; }
static inline int ReleaseDC(HWND, HDC) { return 1; }
static inline BOOL TextOutA(HDC, int, int, LPCSTR, int) { return TRUE; }
#define TextOut TextOutA
static inline COLORREF SetTextColor(HDC, COLORREF) { return 0; }
static inline HKL GetKeyboardLayout(DWORD) { return nullptr; }
#define TRANSPARENT 1
#define TA_CENTER 6
#define SRCCOPY 0x00CC0020
#define COLORONCOLOR 3
#define FW_NORMAL 400
#define FF_SWISS 32
#define DEFAULT_PITCH 0
#define ANSI_CHARSET 0
#define OUT_RASTER_PRECIS 6
#define CLIP_DEFAULT_PRECIS 0
#define PROOF_QUALITY 2

SHORT GetKeyState(int key);

// A memory-backed stand-in for the GDI device contexts and DIB sections that the software
// surfaces draw through. Only 16 and 32 bit sections and SRCCOPY blits exist.
HDC CreateCompatibleDC(HDC reference);
HBITMAP CreateDIBSection(HDC dc, const BITMAPINFO * info, UINT usage, void ** bits, HANDLE section, DWORD offset);
HGDIOBJ SelectObject(HDC dc, HGDIOBJ object);
BOOL DeleteObject(HGDIOBJ object);
BOOL DeleteDC(HDC dc);
int GetObjectA(HANDLE object, int size, LPVOID buffer);
#define GetObject GetObjectA
int SetStretchBltMode(HDC dc, int mode);
BOOL StretchBlt(HDC dest, int dx, int dy, int dw, int dh, HDC source, int sx, int sy, int sw, int sh, DWORD rop);
BOOL GdiFlush(void);
static inline HFONT CreateFontA(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR) { return nullptr; }
#define CreateFont CreateFontA
static inline int SetBkMode(HDC, int) { return 0; }
static inline UINT SetTextAlign(HDC, UINT) { return 0; }
static inline LRESULT DefWindowProcW(HWND, UINT, WPARAM, LPARAM) { return 0; }
static inline void InitCommonControls(void) {}
static inline UINT MapVirtualKeyExW(UINT, UINT, HKL) { return 0; }
static inline WCHAR * CharUpperW(WCHAR * text) { for (WCHAR * p = text; *p; ++p) *p = (WCHAR)towupper((wint_t)*p); return text; }
// Window-message watching and the SDL window class exist only on Windows.
template <class F> static inline BOOL SetWindowSubclass(HWND, F, UINT_PTR, DWORD_PTR) { return TRUE; }
template <class F> static inline BOOL RemoveWindowSubclass(HWND, F, UINT_PTR) { return TRUE; }
static inline LRESULT DefSubclassProc(HWND, UINT, WPARAM, LPARAM) { return 0; }
#define SDL_RegisterApp(name, style, instance) (true)
static inline void SDL_UnregisterApp(void) {}
static inline BOOL AttachConsole(DWORD) { return FALSE; }

typedef struct _IMAGE_DOS_HEADER { WORD e_magic; BYTE e_pad[58]; LONG e_lfanew; } IMAGE_DOS_HEADER;
typedef struct _IMAGE_OPTIONAL_HEADER32 { WORD Magic; BYTE a[26]; DWORD ImageBase; BYTE b[24]; DWORD SizeOfImage; BYTE c[164]; } IMAGE_OPTIONAL_HEADER32;
typedef struct _IMAGE_NT_HEADERS32 { DWORD Signature; BYTE FileHeader[20]; IMAGE_OPTIONAL_HEADER32 OptionalHeader; } IMAGE_NT_HEADERS32, IMAGE_NT_HEADERS;

typedef int GET_FILEEX_INFO_LEVELS;
#define GetFileExInfoStandard 0
BOOL GetFileAttributesExA(LPCSTR name, GET_FILEEX_INFO_LEVELS level, LPVOID data);
#define GetFileAttributesEx GetFileAttributesExA
void GlobalMemoryStatus(MEMORYSTATUS * status);
BOOL MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags);
int GetDateFormatA(LCID locale, DWORD flags, const SYSTEMTIME * time, LPCSTR format, LPSTR out, int size);
int GetTimeFormatA(LCID locale, DWORD flags, const SYSTEMTIME * time, LPCSTR format, LPSTR out, int size);
#define GetDateFormat GetDateFormatA
#define GetTimeFormat GetTimeFormatA
char const * Last_Error_Text(unsigned int error);
static inline int _controlfp_s(unsigned int * current, unsigned int, unsigned int) { if (current) *current = 0; return 0; }

#define CP_ACP 0
#define CP_UTF8 65001
#define ERROR_ALREADY_EXISTS 183
#define SW_RESTORE 9
#define MUTEX_ALL_ACCESS 0x1F0001
#define LANG_USER_DEFAULT 0x0400
#define TIME_NOSECONDS 2
#define TIME_NOMINUTESORSECONDS 1
#define SM_CXDOUBLECLK 36
#define MAPVK_VK_TO_CHAR 2
#define MAPVK_VSC_TO_VK_EX 3
#define WM_CANCELMODE 0x1F
#define WM_CAPTURECHANGED 0x215
#define WM_EXITMENULOOP 0x212
#define WM_EXITSIZEMOVE 0x232
#define VK_SELECT 0x29
#define VK_EXECUTE 0x2B
#define VK_HELP 0x2F
#define VK_SLEEP 0x5F
#define VK_VOLUME_MUTE 0xAD
#define VK_VOLUME_DOWN 0xAE
#define VK_VOLUME_UP 0xAF
#define VK_MEDIA_NEXT_TRACK 0xB0
#define VK_MEDIA_PREV_TRACK 0xB1
#define VK_MEDIA_STOP 0xB2
#define VK_MEDIA_PLAY_PAUSE 0xB3
#define TEXT(x) x

int LoadStringA(HMODULE module, UINT id, LPSTR buffer, int size);
#define LoadString LoadStringA
HMODULE LoadLibraryA(LPCSTR name);
#define LoadLibrary LoadLibraryA
static inline UINT GetACP(void) { return CP_UTF8; }
static inline DWORD GetFileVersionInfoSizeA(LPCSTR, LPDWORD) { return 0; }
#define GetFileVersionInfoSize GetFileVersionInfoSizeA
static inline BOOL GetFileVersionInfoA(LPCSTR, DWORD, DWORD, LPVOID) { return FALSE; }
#define GetFileVersionInfo GetFileVersionInfoA
static inline BOOL VerQueryValueA(LPCVOID, LPCSTR, LPVOID *, UINT *) { return FALSE; }
#define VerQueryValue VerQueryValueA
static inline void OutputDebugStringW(const WCHAR *) {}
BOOL GetDiskFreeSpaceExA(LPCSTR path, ULARGE_INTEGER * available, ULARGE_INTEGER * total, ULARGE_INTEGER * totalFree);
#define GetDiskFreeSpaceEx GetDiskFreeSpaceExA
BOOL SetCurrentDirectoryA(LPCSTR path);
#define SetCurrentDirectory SetCurrentDirectoryA
static inline BOOL FreeLibrary(HMODULE) { return TRUE; }
static inline HLOCAL LocalFree(HLOCAL block) { free(block); return nullptr; }
static inline HANDLE GetCurrentProcess(void) { return (HANDLE)(intptr_t)-1; }
static inline int GetSystemMetrics(int) { return 0; }
static inline UINT GetDoubleClickTime(void) { return 500; }
static inline HWND GetCapture(void) { return nullptr; }
static inline HWND SetCapture(HWND) { return nullptr; }
static inline HWND SetFocus(HWND) { return nullptr; }
static inline BOOL InvalidateRect(HWND, const RECT *, BOOL) { return TRUE; }

#ifdef __cplusplus
}
#endif
