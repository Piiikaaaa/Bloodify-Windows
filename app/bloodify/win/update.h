// Updates from the releases of a GitHub repository. `update.txt` beside the program names it ("owner/name") and the
// program's own version; a build without that file never looks. The release workflow writes it.
// A newer release is shown in the window, which asks. After a yes it is fetched into `.update` beside the program, checked against its
// SHA-256, and takes the program's place at the next start, which follows at once, before anything of it is open.
#pragma once
#include <winhttp.h>
#include <bcrypt.h>

#define UP_ZIP "Bloodify-windows-x86_64.zip"
#define UP_LONG 1024
// What a replaced file is called until the next start: a name nobody else's file has.
#define UP_OLD L".bloodify-old"
#define UP_OLD_N 13
// The process a new one waits for before it looks whether it is alone.
#define UP_AFTER L"BLOODIFY_AFTER"

struct up_self { wchar_t dir[MAX_PATH]; char repo[128], version[32]; };

// Whether version `a` is higher than `b`: numbers between points.
static bool up_newer(const char *a, const char *b) {
    for (int i = 0; i < 4; i++) {
        unsigned long x = strtoul(a, (char **)&a, 10), y = strtoul(b, (char **)&b, 10);
        if (x != y) return x > y;
        if (*a == '.') a++;
        if (*b == '.') b++;
    }
    return false;
}
// Only what a repository's name or a version may hold: both become parts of an address.
static bool up_plain(const char *s, const char *also) {
    if (!*s || strstr(s, "..")) return false;
    for (; *s; s++) if (!((*s >= '0' && *s <= '9') || (*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || strchr(also, *s))) return false;
    return true;
}
static bool up_self(struct up_self *u) {
    DWORD n = GetModuleFileNameW(NULL, u->dir, MAX_PATH);
    wchar_t *end = n && n < MAX_PATH ? wcsrchr(u->dir, L'\\') : NULL;
    if (!end) return false;
    *end = 0;
    wchar_t path[UP_LONG];
    _snwprintf_s(path, UP_LONG, _TRUNCATE, L"%ls\\update.txt", u->dir);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    char text[200] = { 0 };
    DWORD got = 0;
    ReadFile(f, text, sizeof text - 1, &got, NULL);
    CloseHandle(f);
    char *next = NULL, *repo = strtok_s(text, "\r\n", &next), *version = strtok_s(NULL, "\r\n", &next);
    if (!repo || !version || strlen(repo) >= sizeof u->repo || strlen(version) >= sizeof u->version || !up_plain(repo, "._-/") || !up_plain(version, ".")) return false;
    strcpy_s(u->repo, sizeof u->repo, repo);
    strcpy_s(u->version, sizeof u->version, version);
    return true;
}

// ---- taking the fetched version's place

// Moves every file under `from` over its namesake under `to`, which stays as `UP_OLD`.
static bool up_move(const wchar_t *from, const wchar_t *to) {
    wchar_t a[UP_LONG], b[UP_LONG], old[UP_LONG];
    _snwprintf_s(a, UP_LONG, _TRUNCATE, L"%ls\\*", from);
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(a, &d);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool good = true;
    do {
        if (!wcscmp(d.cFileName, L".") || !wcscmp(d.cFileName, L"..")) continue;
        _snwprintf_s(a, UP_LONG, _TRUNCATE, L"%ls\\%ls", from, d.cFileName);
        _snwprintf_s(b, UP_LONG, _TRUNCATE, L"%ls\\%ls", to, d.cFileName);
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { CreateDirectoryW(b, NULL); good = up_move(a, b); continue; }
        _snwprintf_s(old, UP_LONG, _TRUNCATE, L"%ls" UP_OLD, b);
        bool had = GetFileAttributesW(b) != INVALID_FILE_ATTRIBUTES;
        good = (!had || MoveFileExW(b, old, MOVEFILE_REPLACE_EXISTING)) && MoveFileExW(a, b, 0);
        if (!good && had) MoveFileExW(old, b, 0); // where it was
    } while (good && FindNextFileW(h, &d));
    FindClose(h);
    return good;
}
// Ends what `up_move` did (`restore`), or clears its old files away.
static void up_old(const wchar_t *dir, bool restore) {
    wchar_t a[UP_LONG], b[UP_LONG];
    _snwprintf_s(a, UP_LONG, _TRUNCATE, L"%ls\\*", dir);
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(a, &d);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!wcscmp(d.cFileName, L".") || !wcscmp(d.cFileName, L"..") || !wcscmp(d.cFileName, L".update")) continue;
        _snwprintf_s(a, UP_LONG, _TRUNCATE, L"%ls\\%ls", dir, d.cFileName);
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { up_old(a, restore); continue; }
        size_t n = wcslen(a);
        if (n < UP_OLD_N || wcscmp(a + n - UP_OLD_N, UP_OLD)) continue;
        if (restore) { wcscpy_s(b, UP_LONG, a); b[n - UP_OLD_N] = 0; MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING); }
        else DeleteFileW(a);
    } while (FindNextFileW(h, &d));
    FindClose(h);
}
// Called by the only Bloodify there is, before it opens anything. True: the new one was started, and this one must end.
static bool up_apply(HANDLE only_one) {
    struct up_self u;
    if (!up_self(&u)) return false;
    up_old(u.dir, false);
    // Version 1.0.1 left this one behind.
    wchar_t first[UP_LONG];
    _snwprintf_s(first, UP_LONG, _TRUNCATE, L"%ls\\Bloodify.exe.old", u.dir);
    DeleteFileW(first);
    wchar_t ready[UP_LONG], from[UP_LONG];
    _snwprintf_s(ready, UP_LONG, _TRUNCATE, L"%ls\\.update\\ready", u.dir);
    _snwprintf_s(from, UP_LONG, _TRUNCATE, L"%ls\\.update\\new\\Bloodify", u.dir);
    // The mark goes first: a version that can't be put in place is not tried at every start.
    if (!DeleteFileW(ready)) return false;
    if (!up_move(from, u.dir)) { up_old(u.dir, true); return false; }
    wchar_t exe[MAX_PATH];
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH)) return false;
    size_t n = wcslen(exe); // Windows may give the name it has by now: start the one it had
    if (n > UP_OLD_N && !wcscmp(exe + n - UP_OLD_N, UP_OLD)) exe[n - UP_OLD_N] = 0;
    wchar_t *line = _wcsdup(GetCommandLineW());
    STARTUPINFOW s = { .cb = sizeof s };
    PROCESS_INFORMATION p = { 0 };
    CloseHandle(only_one); // or the new one would take this one for running
    bool started = line && CreateProcessW(exe, line, NULL, NULL, FALSE, 0, NULL, NULL, &s, &p);
    free(line);
    if (!started) return false;
    CloseHandle(p.hThread);
    CloseHandle(p.hProcess);
    return true;
}

// ---- fetching

// GETs https://github.com/<path> into `file`, or into `text`. Redirects are followed, but never off HTTPS.
static bool up_get(const char *path, const wchar_t *file, char *text, size_t room) {
    wchar_t where[512];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, where, 512)) return false;
    HINTERNET s = WinHttpOpen(L"Bloodify-update", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
    HINTERNET c = s ? WinHttpConnect(s, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0) : NULL;
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", where, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : NULL;
    DWORD status = 0, size = sizeof status, got = 0;
    bool good = r && WinHttpSendRequest(r, NULL, 0, NULL, 0, 0, 0) && WinHttpReceiveResponse(r, NULL) &&
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &status, &size, NULL) && status == 200;
    HANDLE f = good && file ? CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL) : INVALID_HANDLE_VALUE;
    if (file) good = good && f != INVALID_HANDLE_VALUE;
    size_t all = 0;
    static uint8_t piece[65536]; // one thread fetches
    while (good) {
        if (!WinHttpReadData(r, piece, sizeof piece, &got)) { good = false; break; }
        if (!got) break;
        all += got;
        DWORD put = 0;
        if (file) good = all < (200u << 20) && WriteFile(f, piece, got, &put, NULL) && put == got;
        else if ((good = all < room)) memcpy(text + all - got, piece, got);
    }
    if (good && !file) text[all] = 0;
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    if (s) WinHttpCloseHandle(s);
    return good;
}
// The file's SHA-256 as 64 signs.
static bool up_hash(const wchar_t *file, char out[65]) {
    HANDLE f = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    BCRYPT_ALG_HANDLE a = NULL;
    BCRYPT_HASH_HANDLE h = NULL;
    uint8_t sum[32], piece[16384];
    DWORD got = 0;
    bool good = !BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, NULL, 0) && !BCryptCreateHash(a, &h, NULL, 0, NULL, 0, 0);
    while (good && (good = ReadFile(f, piece, sizeof piece, &got, NULL)) && got) good = !BCryptHashData(h, piece, got, 0);
    good = good && !BCryptFinishHash(h, sum, sizeof sum, 0);
    for (int i = 0; good && i < 32; i++) sprintf_s(out + 2 * i, 3, "%02x", sum[i]);
    if (h) BCryptDestroyHash(h);
    if (a) BCryptCloseAlgorithmProvider(a, 0);
    CloseHandle(f);
    return good;
}
// Windows' own tar reads zips.
static bool up_unpack(const wchar_t *zip, const wchar_t *into) {
    wchar_t tar[MAX_PATH], line[2 * UP_LONG + MAX_PATH];
    UINT n = GetSystemDirectoryW(tar, MAX_PATH);
    if (!n || n > MAX_PATH - 10) return false;
    wcscat_s(tar, MAX_PATH, L"\\tar.exe");
    _snwprintf_s(line, ARRAYSIZE(line), _TRUNCATE, L"\"%ls\" -xf \"%ls\" -C \"%ls\"", tar, zip, into);
    STARTUPINFOW s = { .cb = sizeof s };
    PROCESS_INFORMATION p = { 0 };
    if (!CreateProcessW(tar, line, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &s, &p)) return false;
    DWORD code = 1;
    bool good = WaitForSingleObject(p.hProcess, 120000) == WAIT_OBJECT_0 && GetExitCodeProcess(p.hProcess, &code) && !code;
    CloseHandle(p.hThread);
    CloseHandle(p.hProcess);
    return good;
}
// The newest release's version: 1 it is newer than ours, 0 it isn't, -1 it couldn't be asked.
static int up_look(const struct up_self *u, char latest[64]) {
    char url[400];
    snprintf(url, sizeof url, "/%s/releases/latest/download/version.txt", u->repo);
    if (!up_get(url, NULL, latest, 64)) return -1;
    latest[strcspn(latest, "\r\n ")] = 0;
    return up_plain(latest, ".") ? up_newer(latest, u->version) : -1;
}
static bool up_latest(const struct up_self *u, char latest[64]) { return up_look(u, latest) == 1; }
// Fetches that release. True once it is waiting for the next start.
static bool up_fetch(const struct up_self *u, const char *latest) {
    char url[400], sum[200], ours[65];
    wchar_t dir[UP_LONG], zip[UP_LONG], into[UP_LONG], exe[UP_LONG], ready[UP_LONG];
    _snwprintf_s(dir, UP_LONG, _TRUNCATE, L"%ls\\.update", u->dir);
    _snwprintf_s(zip, UP_LONG, _TRUNCATE, L"%ls\\new.zip", dir);
    _snwprintf_s(into, UP_LONG, _TRUNCATE, L"%ls\\new", dir);
    _snwprintf_s(exe, UP_LONG, _TRUNCATE, L"%ls\\Bloodify\\Bloodify.exe", into);
    _snwprintf_s(ready, UP_LONG, _TRUNCATE, L"%ls\\ready", dir);
    DeleteFileW(ready);
    // Fails where the program may not be written to: then there are no updates.
    if (!CreateDirectoryW(dir, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    CreateDirectoryW(into, NULL);
    snprintf(url, sizeof url, "/%s/releases/download/v%s/" UP_ZIP ".sha256", u->repo, latest);
    if (!up_get(url, NULL, sum, sizeof sum)) return false;
    snprintf(url, sizeof url, "/%s/releases/download/v%s/" UP_ZIP, u->repo, latest);
    bool good = up_get(url, zip, NULL, 0) && up_hash(zip, ours) && !_strnicmp(ours, sum, 64) && up_unpack(zip, into) && GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES;
    DeleteFileW(zip);
    if (!good) return false;
    HANDLE f = CreateFileW(ready, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    CloseHandle(f);
    return true;
}
// ---- asking, and starting again

static void up_wait_for_the_old(void) {
    wchar_t pid[16];
    DWORD n = GetEnvironmentVariableW(UP_AFTER, pid, 16);
    if (!n || n >= 16) return;
    SetEnvironmentVariableW(UP_AFTER, NULL);
    HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, wcstoul(pid, NULL, 10));
    if (!p) return;
    WaitForSingleObject(p, 30000);
    CloseHandle(p);
}
// Starts the program again; the new one waits until this one is gone. The caller ends this one.
static bool up_again(void) {
    wchar_t exe[MAX_PATH], pid[16];
    DWORD n = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (!n || n >= MAX_PATH) return false;
    _snwprintf_s(pid, 16, _TRUNCATE, L"%lu", GetCurrentProcessId());
    SetEnvironmentVariableW(UP_AFTER, pid);
    wchar_t *line = _wcsdup(GetCommandLineW());
    STARTUPINFOW s = { .cb = sizeof s };
    PROCESS_INFORMATION p = { 0 };
    bool started = line && CreateProcessW(exe, line, NULL, NULL, FALSE, 0, NULL, NULL, &s, &p);
    SetEnvironmentVariableW(UP_AFTER, NULL);
    free(line);
    if (!started) return false;
    CloseHandle(p.hThread);
    CloseHandle(p.hProcess);
    return true;
}
// ---- what the window shows and asks for. The asking is its own (`draw_update`); here is only what it needs to know.

// As `state.blood` numbers them. `UP_READY`: this copy can update itself, and nothing has been looked for yet.
enum { UP_CHECKING = 1, UP_CURRENT, UP_AVAILABLE, UP_FETCHING, UP_CHECK_FAILED, UP_FETCH_FAILED, UP_CANNOT, UP_READY };
enum { UP_DO_CHECK = 1, UP_DO_FETCH };
static SRWLOCK up_lock = SRWLOCK_INIT;
static char up_both[160]; // our version, and the newer one if one is known, with a line break between
static HANDLE up_wake;
static _Atomic int up_wanted;
static void (*up_tell)(int);
static HWND up_window;
static UINT up_restart; // the window's message that ends the program

static void up_keep(const char *ours, const char *latest) {
    AcquireSRWLockExclusive(&up_lock);
    snprintf(up_both, sizeof up_both, "%s\n%s", ours, latest);
    ReleaseSRWLockExclusive(&up_lock);
}
static uint64_t up_versions(uint8_t *out, size_t room) {
    AcquireSRWLockShared(&up_lock);
    size_t n = strlen(up_both);
    if (n > room) n = 0;
    memcpy(out, up_both, n);
    ReleaseSRWLockShared(&up_lock);
    return n;
}
static void up_do(int what) {
    if (!up_wake) return;
    atomic_store(&up_wanted, what);
    SetEvent(up_wake);
}
// Soon after the start, every six hours (the program may stay by the clock for days), and when asked to. Nothing is
// fetched unless the person asks for it.
static DWORD WINAPI up_run(void *arg) {
    (void)arg;
    static struct up_self u;
    if (!up_self(&u)) { up_tell(UP_CANNOT); return 0; }
    char latest[64] = "";
    up_keep(u.version, latest);
    up_tell(UP_READY);
    for (DWORD wait = 2000;; wait = 6 * 60 * 60 * 1000) {
        WaitForSingleObject(up_wake, wait);
        if (atomic_exchange(&up_wanted, 0) == UP_DO_FETCH && *latest) {
            up_tell(UP_FETCHING);
            if (up_fetch(&u, latest)) {
                PostMessageW(up_window, up_restart, 0, 0);
                return 0;
            }
            up_tell(UP_FETCH_FAILED);
            continue;
        }
        up_tell(UP_CHECKING);
        char found[64];
        int is = up_look(&u, found);
        if (is < 0) { up_tell(UP_CHECK_FAILED); continue; }
        strcpy_s(latest, sizeof latest, is ? found : "");
        up_keep(u.version, latest);
        up_tell(is ? UP_AVAILABLE : UP_CURRENT);
    }
}
static void up_start(HWND window, UINT restart, void (*tell)(int)) {
    static bool begun;
    if (begun) return;
    begun = true;
    up_window = window;
    up_restart = restart;
    up_tell = tell;
    up_wake = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!up_wake) return;
    HANDLE t = CreateThread(NULL, 0, up_run, NULL, 0, NULL);
    if (t) CloseHandle(t);
}
