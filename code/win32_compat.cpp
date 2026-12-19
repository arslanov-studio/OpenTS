// POSIX implementations of the Win32 calls that the engine still makes on Linux.
#ifdef OPENTS_LINUX

#include "windows.h"
#include "hostpath.h"
#include "utf8.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <unistd.h>

#include <mutex>
#include <string>
#include <strings.h>
#include <unordered_map>

namespace {

struct FileObject {
	int fd;
};

struct FindObject {
	DIR * dir;
	std::string directory;
	std::string pattern;
};

thread_local DWORD LastError = 0;

constexpr unsigned long long EpochDifference = 11644473600ULL;

ULONGLONG To_File_Time(time_t seconds, int nanoseconds) {
	return (ULONGLONG(seconds) + EpochDifference) * 10000000ULL + ULONGLONG(nanoseconds) / 100ULL;
}

void Fill_Find_Data(const std::string & directory, const dirent * entry, WIN32_FIND_DATAA * data) {
	memset(data, 0, sizeof(*data));
	snprintf(data->cFileName, sizeof(data->cFileName), "%s", entry->d_name);

	struct stat info;
	std::string full = directory + "/" + entry->d_name;
	if (stat(full.c_str(), &info) == 0) {
		data->dwFileAttributes = S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
		ULONGLONG ft = To_File_Time(info.st_mtime, 0);
		data->ftLastWriteTime.dwLowDateTime = DWORD(ft);
		data->ftLastWriteTime.dwHighDateTime = DWORD(ft >> 32);
		data->nFileSizeLow = DWORD(info.st_size);
		data->nFileSizeHigh = DWORD(ULONGLONG(info.st_size) >> 32);
	}
}

// Advances to the next directory entry that matches the pattern, ignoring case as Windows does.
bool Next_Match(FindObject * find, WIN32_FIND_DATAA * data) {
	while (dirent * entry = readdir(find->dir)) {
		if (fnmatch(find->pattern.c_str(), entry->d_name, FNM_CASEFOLD) == 0) {
			Fill_Find_Data(find->directory, entry, data);
			return true;
		}
	}
	return false;
}

} // namespace

DWORD GetLastError(void) { return LastError; }
void SetLastError(DWORD error) { LastError = error; }

ULONGLONG GetTickCount64(void) {
	timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ULONGLONG(ts.tv_sec) * 1000ULL + ULONGLONG(ts.tv_nsec / 1000000);
}
DWORD GetTickCount(void) { return DWORD(GetTickCount64()); }
DWORD timeGetTime(void) { return DWORD(GetTickCount64()); }
DWORD timeBeginPeriod(UINT) { return 0; }
DWORD timeEndPeriod(UINT) { return 0; }
void Sleep(DWORD milliseconds) { usleep(milliseconds * 1000u); }

BOOL QueryPerformanceCounter(LARGE_INTEGER * value) {
	timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	value->QuadPart = LONGLONG(ts.tv_sec) * 1000000000LL + ts.tv_nsec;
	return TRUE;
}
BOOL QueryPerformanceFrequency(LARGE_INTEGER * value) { value->QuadPart = 1000000000LL; return TRUE; }

void GetSystemTimeAsFileTime(FILETIME * ft) {
	timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	ULONGLONG v = To_File_Time(ts.tv_sec, ts.tv_nsec);
	ft->dwLowDateTime = DWORD(v);
	ft->dwHighDateTime = DWORD(v >> 32);
}

static void Fill_System_Time(const tm & t, SYSTEMTIME * st, WORD ms) {
	st->wYear = WORD(t.tm_year + 1900);
	st->wMonth = WORD(t.tm_mon + 1);
	st->wDayOfWeek = WORD(t.tm_wday);
	st->wDay = WORD(t.tm_mday);
	st->wHour = WORD(t.tm_hour);
	st->wMinute = WORD(t.tm_min);
	st->wSecond = WORD(t.tm_sec);
	st->wMilliseconds = ms;
}

void GetSystemTime(SYSTEMTIME * st) {
	timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	tm t;
	gmtime_r(&ts.tv_sec, &t);
	Fill_System_Time(t, st, WORD(ts.tv_nsec / 1000000));
}

void GetLocalTime(SYSTEMTIME * st) {
	timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	tm t;
	localtime_r(&ts.tv_sec, &t);
	Fill_System_Time(t, st, WORD(ts.tv_nsec / 1000000));
}

BOOL FileTimeToSystemTime(const FILETIME * ft, SYSTEMTIME * st) {
	ULONGLONG v = (ULONGLONG(ft->dwHighDateTime) << 32) | ft->dwLowDateTime;
	time_t seconds = time_t(v / 10000000ULL - EpochDifference);
	tm t;
	gmtime_r(&seconds, &t);
	Fill_System_Time(t, st, WORD((v / 10000ULL) % 1000ULL));
	return TRUE;
}

BOOL FileTimeToLocalFileTime(const FILETIME * ft, FILETIME * local) {
	ULONGLONG v = (ULONGLONG(ft->dwHighDateTime) << 32) | ft->dwLowDateTime;
	time_t seconds = time_t(v / 10000000ULL - EpochDifference);
	tm t;
	localtime_r(&seconds, &t);
	v += ULONGLONG(t.tm_gmtoff) * 10000000ULL;
	local->dwLowDateTime = DWORD(v);
	local->dwHighDateTime = DWORD(v >> 32);
	return TRUE;
}

BOOL SystemTimeToFileTime(const SYSTEMTIME * st, FILETIME * ft) {
	tm t = {};
	t.tm_year = st->wYear - 1900;
	t.tm_mon = st->wMonth - 1;
	t.tm_mday = st->wDay;
	t.tm_hour = st->wHour;
	t.tm_min = st->wMinute;
	t.tm_sec = st->wSecond;
	ULONGLONG v = To_File_Time(timegm(&t), int(st->wMilliseconds) * 1000000L);
	ft->dwLowDateTime = DWORD(v);
	ft->dwHighDateTime = DWORD(v >> 32);
	return TRUE;
}

LONG CompareFileTime(const FILETIME * a, const FILETIME * b) {
	ULONGLONG x = (ULONGLONG(a->dwHighDateTime) << 32) | a->dwLowDateTime;
	ULONGLONG y = (ULONGLONG(b->dwHighDateTime) << 32) | b->dwLowDateTime;
	return x < y ? -1 : (x > y ? 1 : 0);
}

// Directory listings read while matching names by letter case. The game probes many file names
// that do not exist, and rereading a directory for each probe is slow on a memory card, so a
// listing is kept until the game creates, deletes or renames something.
static std::mutex HostListingLock;
static std::unordered_map<std::string, std::unordered_map<std::string, std::string>> HostListings;

static void Host_Forget_Listings(void)
{
	std::lock_guard<std::mutex> guard(HostListingLock);
	HostListings.clear();
}

static std::string Host_Lower(std::string text)
{
	for (char & c : text) c = char(tolower((unsigned char)c));
	return text;
}

// Returns the entry of "directory" that matches "part" whatever its letter case, or an empty string.
static std::string Host_Match_Entry(std::string const & directory, std::string const & part)
{
	std::lock_guard<std::mutex> guard(HostListingLock);
	auto found = HostListings.find(directory);
	if (found == HostListings.end()) {
		std::unordered_map<std::string, std::string> entries;
		if (DIR * dir = opendir(directory.c_str())) {
			while (dirent * entry = readdir(dir)) {
				entries.emplace(Host_Lower(entry->d_name), entry->d_name);
			}
			closedir(dir);
		}
		found = HostListings.emplace(directory, std::move(entries)).first;
	}
	auto match = found->second.find(Host_Lower(part));
	return match != found->second.end() ? match->second : std::string();
}

// Turns a Windows-style path into one that exists on this file system: backslashes become
// slashes and, where an exact match is missing, each component matches a directory entry
// whatever its letter case. A path with no match is returned with only the slashes changed.
std::string Host_Path(char const * name)
{
	std::string path(name != nullptr ? name : "");
	for (char & c : path) if (c == '\\') c = '/';

	struct stat info;
	if (path.empty() || lstat(path.c_str(), &info) == 0) return path;

	std::string result;
	size_t position = 0;
	if (path[0] == '/') {
		result = "/";
		position = 1;
	}
	while (position < path.size()) {
		size_t end = path.find('/', position);
		if (end == std::string::npos) end = path.size();
		std::string part = path.substr(position, end - position);
		position = end + 1;
		if (part.empty() || part == ".") continue;

		std::string candidate = result + part;
		if (part != ".." && lstat(candidate.c_str(), &info) != 0) {
			std::string const real = Host_Match_Entry(result.empty() ? "." : result, part);
			if (!real.empty()) {
				candidate = result + real;
			}
		}
		result = candidate;
		if (end < path.size()) result += '/';
	}
	if (!path.empty() && path.back() == '/' && !result.empty() && result.back() != '/') result += '/';
	return result;
}

// Opens a file by a Windows-style name. Opening for writing can create the file, so the
// remembered directory listings are dropped.
FILE * Host_Fopen(char const * name, char const * mode)
{
	FILE * file = fopen(Host_Path(name).c_str(), mode);
	if (mode != nullptr && strpbrk(mode, "wa+") != nullptr) Host_Forget_Listings();
	return file;
}

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD disposition, DWORD, HANDLE) {
	int flags = (access & GENERIC_WRITE) ? ((access & GENERIC_READ) ? O_RDWR : O_WRONLY) : O_RDONLY;
	switch (disposition) {
		case CREATE_NEW: flags |= O_CREAT | O_EXCL; break;
		case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
		case OPEN_ALWAYS: flags |= O_CREAT; break;
		case TRUNCATE_EXISTING: flags |= O_TRUNC; break;
		default: break;
	}
	int fd = open(Host_Path(name).c_str(), flags, 0644);
	if ((flags & (O_CREAT | O_TRUNC)) != 0) Host_Forget_Listings();
	if (fd < 0) {
		LastError = DWORD(errno);
		return INVALID_HANDLE_VALUE;
	}
	return new FileObject{fd};
}

BOOL ReadFile(HANDLE file, LPVOID buffer, DWORD count, LPDWORD done, LPOVERLAPPED) {
	ssize_t n = read(static_cast<FileObject *>(file)->fd, buffer, count);
	if (done != nullptr) *done = n < 0 ? 0 : DWORD(n);
	return n >= 0;
}

BOOL WriteFile(HANDLE file, LPCVOID buffer, DWORD count, LPDWORD done, LPOVERLAPPED) {
	ssize_t n = write(static_cast<FileObject *>(file)->fd, buffer, count);
	if (done != nullptr) *done = n < 0 ? 0 : DWORD(n);
	return n >= 0;
}

BOOL CloseHandle(HANDLE handle) {
	if (handle == nullptr || handle == INVALID_HANDLE_VALUE) return FALSE;
	FileObject * file = static_cast<FileObject *>(handle);
	close(file->fd);
	delete file;
	return TRUE;
}

DWORD GetFileSize(HANDLE file, LPDWORD high) {
	struct stat info;
	if (fstat(static_cast<FileObject *>(file)->fd, &info) != 0) return INVALID_FILE_SIZE;
	if (high != nullptr) *high = DWORD(ULONGLONG(info.st_size) >> 32);
	return DWORD(info.st_size);
}

DWORD SetFilePointer(HANDLE file, LONG distance, LONG * high, DWORD method) {
	off_t offset = off_t(distance);
	if (high != nullptr) offset |= off_t(*high) << 32;
	int whence = method == FILE_CURRENT ? SEEK_CUR : (method == FILE_END ? SEEK_END : SEEK_SET);
	off_t result = lseek(static_cast<FileObject *>(file)->fd, offset, whence);
	if (result < 0) return INVALID_SET_FILE_POINTER;
	if (high != nullptr) *high = LONG(ULONGLONG(result) >> 32);
	return DWORD(result);
}

BOOL FlushFileBuffers(HANDLE file) { return fsync(static_cast<FileObject *>(file)->fd) == 0; }

DWORD GetFileAttributesA(LPCSTR name) {
	struct stat info;
	if (stat(Host_Path(name).c_str(), &info) != 0) return INVALID_FILE_ATTRIBUTES;
	return S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}

BOOL DeleteFileA(LPCSTR name) { Host_Forget_Listings(); return unlink(Host_Path(name).c_str()) == 0; }

BOOL CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists) {
	std::string source = Host_Path(from), target = Host_Path(to);
	Host_Forget_Listings();
	if (failIfExists && access(target.c_str(), F_OK) == 0) return FALSE;
	FILE * in = fopen(source.c_str(), "rb");
	if (in == nullptr) return FALSE;
	FILE * out = fopen(target.c_str(), "wb");
	if (out == nullptr) { fclose(in); return FALSE; }
	char block[65536];
	size_t n;
	bool ok = true;
	while ((n = fread(block, 1, sizeof(block), in)) > 0) {
		if (fwrite(block, 1, n, out) != n) { ok = false; break; }
	}
	fclose(in);
	return fclose(out) == 0 && ok;
}

BOOL CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES) { Host_Forget_Listings(); return mkdir(Host_Path(name).c_str(), 0755) == 0; }

HANDLE FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATAA * data) {
	std::string full(pattern);
	for (char & c : full) if (c == '\\') c = '/';
	size_t slash = full.find_last_of('/');
	std::string directory = slash == std::string::npos ? "." : full.substr(0, slash);
	std::string mask = slash == std::string::npos ? full : full.substr(slash + 1);

	directory = Host_Path(directory.c_str());
	DIR * dir = opendir(directory.c_str());
	if (dir == nullptr) return INVALID_HANDLE_VALUE;
	FindObject * find = new FindObject{dir, directory, mask};
	if (!Next_Match(find, data)) {
		closedir(dir);
		delete find;
		return INVALID_HANDLE_VALUE;
	}
	return find;
}

BOOL FindNextFileA(HANDLE find, WIN32_FIND_DATAA * data) { return Next_Match(static_cast<FindObject *>(find), data); }

BOOL FindClose(HANDLE find) {
	FindObject * object = static_cast<FindObject *>(find);
	if (object == nullptr || find == INVALID_HANDLE_VALUE) return FALSE;
	closedir(object->dir);
	delete object;
	return TRUE;
}

DWORD GetModuleFileNameA(HMODULE, LPSTR name, DWORD size) {
	ssize_t n = readlink("/proc/self/exe", name, size > 0 ? size - 1 : 0);
	if (n < 0) n = 0;
	if (size > 0) name[n] = '\0';
	return DWORD(n);
}

HMODULE GetModuleHandleA(LPCSTR) { return nullptr; }

UINT GetWindowsDirectoryA(LPSTR buffer, UINT size) {
	snprintf(buffer, size, "%s", "/");
	return 1;
}

void OutputDebugStringA(LPCSTR text) { fputs(text, stderr); }

// Code page 437 above 0x7F, which utf8.cpp does not tabulate.
static char32_t const Oem437High[128] = {
	0x00C7,0x00FC,0x00E9,0x00E2,0x00E4,0x00E0,0x00E5,0x00E7,0x00EA,0x00EB,0x00E8,0x00EF,0x00EE,0x00EC,0x00C4,0x00C5,
	0x00C9,0x00E6,0x00C6,0x00F4,0x00F6,0x00F2,0x00FB,0x00F9,0x00FF,0x00D6,0x00DC,0x00A2,0x00A3,0x00A5,0x20A7,0x0192,
	0x00E1,0x00ED,0x00F3,0x00FA,0x00F1,0x00D1,0x00AA,0x00BA,0x00BF,0x2310,0x00AC,0x00BD,0x00BC,0x00A1,0x00AB,0x00BB,
	0x2591,0x2592,0x2593,0x2502,0x2524,0x2561,0x2562,0x2556,0x2555,0x2563,0x2551,0x2557,0x255D,0x255C,0x255B,0x2510,
	0x2514,0x2534,0x252C,0x251C,0x2500,0x253C,0x255E,0x255F,0x255A,0x2554,0x2569,0x2566,0x2560,0x2550,0x256C,0x2567,
	0x2568,0x2564,0x2565,0x2559,0x2558,0x2552,0x2553,0x256B,0x256A,0x2518,0x250C,0x2588,0x2584,0x258C,0x2590,0x2580,
	0x03B1,0x00DF,0x0393,0x03C0,0x03A3,0x03C3,0x00B5,0x03C4,0x03A6,0x0398,0x03A9,0x03B4,0x221E,0x03C6,0x03B5,0x2229,
	0x2261,0x00B1,0x2265,0x2264,0x2320,0x2321,0x00F7,0x2248,0x00B0,0x2219,0x00B7,0x221A,0x207F,0x00B2,0x25A0,0x00A0,
};

// Returns the byte that shows the code point in a single-byte code page, or -1.
static int Single_Byte_Of(UINT page, unsigned code) {
	if (code < 0x80) return int(code);
	for (int byte = 0x80; byte <= 0xFF; ++byte) {
		char32_t const known = (page == 437) ? Oem437High[byte - 0x80] : UTF8::Windows_Code(page, (unsigned char)byte);
		if (known == code) return byte;
	}
	return -1;
}

int WideCharToMultiByte(UINT page, DWORD, LPCWSTR wide, int wideCount, LPSTR out, int outCount, LPCSTR, LPBOOL defaulted) {
	if (defaulted != nullptr) *defaulted = FALSE;
	int length = wideCount;
	if (length < 0) {
		length = 0;
		while (wide[length] != 0) ++length;
		++length;
	}
	if (page == 437 || page == 1250 || page == 1251 || page == 1252 || page == 1253 || page == 1254 || page == 1257) {
		// A character the page lacks becomes '?' and is reported through "defaulted", as Windows does.
		if (outCount == 0) return length;
		if (length > outCount) return 0;
		for (int i = 0; i < length; ++i) {
			int const byte = Single_Byte_Of(page, unsigned(wide[i]));
			if (byte < 0) {
				out[i] = '?';
				if (defaulted != nullptr) *defaulted = TRUE;
			} else {
				out[i] = char(byte);
			}
		}
		return length;
	}
	std::string utf8;
	for (int i = 0; i < length; ++i) {
		unsigned c = unsigned(wide[i]);
		if (c < 0x80) utf8 += char(c);
		else if (c < 0x800) { utf8 += char(0xC0 | (c >> 6)); utf8 += char(0x80 | (c & 0x3F)); }
		else if (c < 0x10000) { utf8 += char(0xE0 | (c >> 12)); utf8 += char(0x80 | ((c >> 6) & 0x3F)); utf8 += char(0x80 | (c & 0x3F)); }
		else { utf8 += char(0xF0 | (c >> 18)); utf8 += char(0x80 | ((c >> 12) & 0x3F)); utf8 += char(0x80 | ((c >> 6) & 0x3F)); utf8 += char(0x80 | (c & 0x3F)); }
	}
	if (outCount == 0) return int(utf8.size());
	if (int(utf8.size()) > outCount) return 0;
	memcpy(out, utf8.data(), utf8.size());
	return int(utf8.size());
}

int filelength(int fd) {
	struct stat info;
	return fstat(fd, &info) == 0 ? int(info.st_size) : -1;
}

int freopen_s(FILE ** stream, const char * name, const char * mode, FILE * old) {
	Host_Forget_Listings();
	*stream = freopen(Host_Path(name).c_str(), mode, old);
	return *stream == nullptr ? errno : 0;
}

unsigned int _controlfp(unsigned int, unsigned int) { return 0; }

void * _aligned_realloc(void * block, size_t size, size_t alignment) {
	void * fresh = _aligned_malloc(size, alignment);
	if (fresh != nullptr && block != nullptr) {
		memcpy(fresh, block, size);
		free(block);
	}
	return fresh;
}

SHORT GetKeyState(int) { return 0; }

BOOL SetCurrentDirectoryA(LPCSTR path) { return chdir(Host_Path(path).c_str()) == 0; }

BOOL GetDiskFreeSpaceExA(LPCSTR path, ULARGE_INTEGER * available, ULARGE_INTEGER * total, ULARGE_INTEGER * totalFree) {
	struct statvfs info;
	if (statvfs(path != nullptr ? Host_Path(path).c_str() : ".", &info) != 0) return FALSE;
	if (available != nullptr) available->QuadPart = ULONGLONG(info.f_bavail) * info.f_frsize;
	if (total != nullptr) total->QuadPart = ULONGLONG(info.f_blocks) * info.f_frsize;
	if (totalFree != nullptr) totalFree->QuadPart = ULONGLONG(info.f_bfree) * info.f_frsize;
	return TRUE;
}

namespace {

struct LanguageString {
	unsigned id;
	const char * text;
};

const LanguageString LanguageStrings[] = {
#include "language_strings.inc"
};

} // namespace

// The language "module" is the table compiled into the executable, so any name loads it.
HMODULE LoadLibraryA(LPCSTR) { return reinterpret_cast<HMODULE>(const_cast<LanguageString *>(LanguageStrings)); }

int LoadStringA(HMODULE, UINT id, LPSTR buffer, int size) {
	size_t low = 0;
	size_t high = sizeof(LanguageStrings) / sizeof(LanguageStrings[0]);
	while (low < high) {
		size_t middle = (low + high) / 2;
		if (LanguageStrings[middle].id < id) low = middle + 1; else high = middle;
	}
	if (low >= sizeof(LanguageStrings) / sizeof(LanguageStrings[0]) || LanguageStrings[low].id != id || size <= 0) return 0;
	snprintf(buffer, size_t(size), "%s", LanguageStrings[low].text);
	return int(strlen(buffer));
}


BOOL GetFileAttributesExA(LPCSTR name, GET_FILEEX_INFO_LEVELS, LPVOID data) {
	struct stat info;
	if (stat(Host_Path(name).c_str(), &info) != 0) return FALSE;
	WIN32_FILE_ATTRIBUTE_DATA * out = static_cast<WIN32_FILE_ATTRIBUTE_DATA *>(data);
	memset(out, 0, sizeof(*out));
	out->dwFileAttributes = S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
	ULONGLONG ft = To_File_Time(info.st_mtime, 0);
	out->ftLastWriteTime.dwLowDateTime = DWORD(ft);
	out->ftLastWriteTime.dwHighDateTime = DWORD(ft >> 32);
	out->nFileSizeLow = DWORD(info.st_size);
	out->nFileSizeHigh = DWORD(ULONGLONG(info.st_size) >> 32);
	return TRUE;
}

void GlobalMemoryStatus(MEMORYSTATUS * status) {
	struct sysinfo info;
	memset(status, 0, sizeof(*status));
	status->dwLength = sizeof(*status);
	if (sysinfo(&info) == 0) {
		// The fields are 64 bits wide here, so the totals do not wrap on large machines.
		status->dwTotalPhys = SIZE_T(info.totalram) * info.mem_unit;
		status->dwAvailPhys = SIZE_T(info.freeram) * info.mem_unit;
	}
}

BOOL MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags) {
	Host_Forget_Listings();
	std::string source = Host_Path(from), target = Host_Path(to);
	if (!(flags & MOVEFILE_REPLACE_EXISTING) && access(target.c_str(), F_OK) == 0) return FALSE;
	return rename(source.c_str(), target.c_str()) == 0;
}

int GetDateFormatA(LCID, DWORD, const SYSTEMTIME * time, LPCSTR, LPSTR out, int size) {
	tm t = {};
	t.tm_year = time->wYear - 1900; t.tm_mon = time->wMonth - 1; t.tm_mday = time->wDay;
	return int(strftime(out, size_t(size), "%x", &t)) + 1;
}

int GetTimeFormatA(LCID, DWORD flags, const SYSTEMTIME * time, LPCSTR, LPSTR out, int size) {
	tm t = {};
	t.tm_hour = time->wHour; t.tm_min = time->wMinute; t.tm_sec = time->wSecond;
	return int(strftime(out, size_t(size), (flags & TIME_NOSECONDS) ? "%H:%M" : "%H:%M:%S", &t)) + 1;
}

char const * Last_Error_Text(unsigned int error) { return strerror(int(error)); }

// --- GDI stand-in ---------------------------------------------------------------------------

namespace {

struct DibObject {
	int width, height, pitch, bytesPerPixel;
	void * bits;
};

struct DeviceContext {
	DibObject * selected;
};

} // namespace

HDC CreateCompatibleDC(HDC) { return new DeviceContext{nullptr}; }

HBITMAP CreateDIBSection(HDC, const BITMAPINFO * info, UINT, void ** bits, HANDLE, DWORD) {
	int width = info->bmiHeader.biWidth;
	int height = info->bmiHeader.biHeight < 0 ? -info->bmiHeader.biHeight : info->bmiHeader.biHeight;
	int depth = info->bmiHeader.biBitCount;
	if (width <= 0 || height <= 0 || (depth != 16 && depth != 32)) return nullptr;

	DibObject * dib = new DibObject;
	dib->width = width;
	dib->height = height;
	dib->bytesPerPixel = depth / 8;
	dib->pitch = ((width * dib->bytesPerPixel) + 3) & ~3;
	dib->bits = calloc(size_t(dib->pitch), size_t(height));
	if (dib->bits == nullptr) { delete dib; return nullptr; }
	if (bits != nullptr) *bits = dib->bits;
	return dib;
}

HGDIOBJ SelectObject(HDC dc, HGDIOBJ object) {
	DeviceContext * context = static_cast<DeviceContext *>(dc);
	if (context == nullptr) return nullptr;
	DibObject * previous = context->selected;
	context->selected = static_cast<DibObject *>(object);
	return previous;
}

BOOL DeleteObject(HGDIOBJ object) {
	DibObject * dib = static_cast<DibObject *>(object);
	if (dib == nullptr) return FALSE;
	free(dib->bits);
	delete dib;
	return TRUE;
}

BOOL DeleteDC(HDC dc) { delete static_cast<DeviceContext *>(dc); return TRUE; }

int GetObjectA(HANDLE object, int size, LPVOID buffer) {
	DibObject * dib = static_cast<DibObject *>(object);
	if (dib == nullptr || size < int(sizeof(DIBSECTION))) return 0;
	DIBSECTION * out = static_cast<DIBSECTION *>(buffer);
	memset(out, 0, sizeof(*out));
	out->dsBm.bmWidth = dib->width;
	out->dsBm.bmHeight = dib->height;
	out->dsBm.bmWidthBytes = dib->pitch;
	out->dsBm.bmBitsPixel = WORD(dib->bytesPerPixel * 8);
	out->dsBm.bmPlanes = 1;
	out->dsBm.bmBits = dib->bits;
	return int(sizeof(DIBSECTION));
}

int SetStretchBltMode(HDC, int) { return 1; }
BOOL GdiFlush(void) { return TRUE; }

// Copies with nearest-neighbour sampling, clipped to both bitmaps.
BOOL StretchBlt(HDC dest, int dx, int dy, int dw, int dh, HDC source, int sx, int sy, int sw, int sh, DWORD) {
	DeviceContext * dc = static_cast<DeviceContext *>(dest);
	DeviceContext * sc = static_cast<DeviceContext *>(source);
	if (dc == nullptr || sc == nullptr || dc->selected == nullptr || sc->selected == nullptr) return FALSE;
	DibObject * d = dc->selected;
	DibObject * s = sc->selected;
	if (dw == 0 || dh == 0 || sw == 0 || sh == 0 || d->bytesPerPixel != s->bytesPerPixel) return FALSE;

	const int bpp = d->bytesPerPixel;
	for (int y = 0; y < dh; ++y) {
		int ty = dy + y;
		int sy2 = sy + int((long long)y * sh / dh);
		if (ty < 0 || ty >= d->height || sy2 < 0 || sy2 >= s->height) continue;
		unsigned char * out = static_cast<unsigned char *>(d->bits) + size_t(ty) * d->pitch;
		const unsigned char * in = static_cast<const unsigned char *>(s->bits) + size_t(sy2) * s->pitch;
		for (int x = 0; x < dw; ++x) {
			int tx = dx + x;
			int sx2 = sx + int((long long)x * sw / dw);
			if (tx < 0 || tx >= d->width || sx2 < 0 || sx2 >= s->width) continue;
			memcpy(out + size_t(tx) * bpp, in + size_t(sx2) * bpp, size_t(bpp));
		}
	}
	return TRUE;
}

#endif // OPENTS_LINUX

#ifdef OPENTS_LINUX
// Diagnostics for the Linux port: an uncaught exception, a crash signal or an implausibly large
// allocation request prints a backtrace to stderr, which the launcher script keeps in log.txt.
#include <execinfo.h>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <new>

static void Print_Backtrace(char const * why)
{
	void * frames[48];
	int count = backtrace(frames, 48);
	fprintf(stderr, "%s\n", why);
	backtrace_symbols_fd(frames, count, 2);
	fflush(stderr);
}

static void Crash_Signal(int signal_number)
{
	char text[48];
	snprintf(text, sizeof(text), "Fatal signal %d", signal_number);
	Print_Backtrace(text);
	_exit(128 + signal_number);
}

static void Terminate_Handler()
{
	Print_Backtrace("Uncaught C++ exception");
	abort();
}

namespace {
struct DiagnosticsInstaller {
	DiagnosticsInstaller()
	{
		std::set_terminate(Terminate_Handler);
		signal(SIGSEGV, Crash_Signal);
		signal(SIGBUS, Crash_Signal);
		signal(SIGFPE, Crash_Signal);
	}
} DiagnosticsInstance;
}

static void * Checked_Allocate(std::size_t size)
{
	if (size > (std::size_t(256) << 20)) {
		char text[96];
		snprintf(text, sizeof(text), "Allocation request of %zu bytes", size);
		Print_Backtrace(text);
	}
	void * memory = malloc(size != 0 ? size : 1);
	if (memory == nullptr) throw std::bad_alloc();
	return memory;
}

void * operator new(std::size_t size) { return Checked_Allocate(size); }
void * operator new[](std::size_t size) { return Checked_Allocate(size); }
void operator delete(void * memory) noexcept { free(memory); }
void operator delete[](void * memory) noexcept { free(memory); }
void operator delete(void * memory, std::size_t) noexcept { free(memory); }
void operator delete[](void * memory, std::size_t) noexcept { free(memory); }

#endif // OPENTS_LINUX
