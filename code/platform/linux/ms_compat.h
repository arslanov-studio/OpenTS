// Forced into every Linux translation unit. Supplies the MSVC keywords and C runtime names
// that the inherited sources use without including a Windows header.
#pragma once

#ifdef OPENTS_LINUX

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <ctype.h>
#include <wchar.h>
#include <alloca.h>
#include <sys/timeb.h>

#define __cdecl
#define __stdcall
#define __fastcall
#define __thiscall
#define __forceinline inline __attribute__((always_inline))
// __declspec (property, align, noreturn, thread) is handled by clang under -fms-extensions.

// __int8 .. __int64 are built into clang under -fms-extensions.

#define _stricmp strcasecmp
#define stricmp strcasecmp
#define _strnicmp strncasecmp
#define strnicmp strncasecmp
#define _strdup strdup
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define _unlink unlink
#define _getcwd getcwd
#define _chdir chdir
#define _alloca alloca
#define _wcsicmp wcscasecmp

static inline char * itoa(int v, char * buf, int radix) {
	if (radix == 16) snprintf(buf, 34, "%x", v); else if (radix == 8) snprintf(buf, 34, "%o", v); else snprintf(buf, 34, "%d", v);
	return buf;
}
#define _itoa itoa
#define _ltoa itoa

#define _MAX_PATH 260
#define _MAX_DRIVE 3
#define _MAX_DIR 256
#define _MAX_FNAME 256
#define _MAX_EXT 256

#endif

#ifdef OPENTS_LINUX
#include <stdarg.h>
#define IN
#define OUT
#define OPTIONAL
#define _Printf_format_string_
#define _In_
#define _Out_
#define _Inout_
#define _In_opt_
#define _Out_opt_
#define _Success_(x)
#define _Check_return_
#define _Ret_maybenull_
#define _Analysis_assume_(x)
#define __analysis_assume(x)
#define _CRTIMP
#define _CRT_SECURE_NO_WARNINGS
#define _aligned_free free
void * _aligned_realloc(void * block, size_t size, size_t alignment);
static inline void * _aligned_malloc(size_t size, size_t alignment) { void * p = nullptr; return posix_memalign(&p, alignment < sizeof(void *) ? sizeof(void *) : alignment, size) == 0 ? p : nullptr; }
#endif
