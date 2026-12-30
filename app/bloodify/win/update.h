// Updates from the releases of a GitHub repository. `update.txt` beside the program names it ("owner/name") and the
// program's own version; a build without that file never looks. The release workflow writes it.
// A newer release is fetched into `.update` beside the program, checked against its SHA-256, and takes the program's place
// at the next start, before anything of it is open. What it replaces stays as `.old` until the start after that.
#pragma once
#include <winhttp.h>
#include <bcrypt.h>

#define UP_ZIP "Bloodify-windows-x86_64.zip"
#define UP_LONG 1024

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

// Moves every file under `from` over its namesake under `to`, which stays as `.old`.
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
        _snwprintf_s(old, UP_LONG, _TRUNCATE, L"%ls.old", b);
        bool had = GetFileAttributesW(b) != INVALID_FILE_ATTRIBUTES;
        good = (!had || MoveFileExW(b, old, MOVEFILE_REPLACE_EXISTING)) && MoveFileExW(a, b, 0);
        if (!good && had) MoveFileExW(old, b, 0); // where it was
    } while (good && FindNextFileW(h, &d));
    FindClose(h);
    return good;
}
// Ends what `up_move` did (`restore`), or clears its `.old` files away.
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
        if (n < 4 || wcscmp(a + n - 4, L".old")) continue;
        if (restore) { wcscpy_s(b, UP_LONG, a); b[n - 4] = 0; MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING); }
        else DeleteFileW(a);
    } while (FindNextFileW(h, &d));
    FindClose(h);
}
// Called by the only Bloodify there is, before it opens anything. True: the new one was started, and this one must end.
static bool up_apply(HANDLE only_one) {
    struct up_self u;
    if (!up_self(&u)) return false;
    up_old(u.dir, false);
    wchar_t ready[UP_LONG], from[UP_LONG];
    _snwprintf_s(ready, UP_LONG, _TRUNCATE, L"%ls\\.update\\ready", u.dir);
    _snwprintf_s(from, UP_LONG, _TRUNCATE, L"%ls\\.update\\new\\Bloodify", u.dir);
    // The mark goes first: a version that can't be put in place is not tried at every start.
    if (!DeleteFileW(ready)) return false;
    if (!up_move(from, u.dir)) { up_old(u.dir, true); return false; }
    wchar_t exe[MAX_PATH];
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH)) return false;
    size_t n = wcslen(exe); // Windows may give the name it has by now: start the one it had
    if (n > 4 && !wcscmp(exe + n - 4, L".old")) exe[n - 4] = 0;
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
// One look for a newer release. True once one is waiting for the next start.
static bool up_look(const struct up_self *u) {
    char url[400], latest[64], sum[200], ours[65];
    snprintf(url, sizeof url, "/%s/releases/latest/download/version.txt", u->repo);
    if (!up_get(url, NULL, latest, sizeof latest)) return false;
    latest[strcspn(latest, "\r\n ")] = 0;
    if (!up_plain(latest, ".") || !up_newer(latest, u->version)) return false;
    wchar_t dir[UP_LONG], zip[UP_LONG], into[UP_LONG], exe[UP_LONG], ready[UP_LONG];
    _snwprintf_s(dir, UP_LONG, _TRUNCATE, L"%ls\\.update", u->dir);
    _snwprintf_s(zip, UP_LONG, _TRUNCATE, L"%ls\\new.zip", dir);
    _snwprintf_s(into, UP_LONG, _TRUNCATE, L"%ls\\new", dir);
    _snwprintf_s(exe, UP_LONG, _TRUNCATE, L"%ls\\Bloodify\\Bloodify.exe", into);
    _snwprintf_s(ready, UP_LONG, _TRUNCATE, L"%ls\\ready", dir);
    if (GetFileAttributesW(ready) != INVALID_FILE_ATTRIBUTES) return true;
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
// Soon after the start, and every six hours: the program may stay by the clock for days.
static DWORD WINAPI up_run(void *arg) {
    (void)arg;
    static struct up_self u;
    if (!up_self(&u)) return 0;
    Sleep(15000);
    while (!up_look(&u)) Sleep(6 * 60 * 60 * 1000);
    return 0;
}
static void up_start(void) {
    static bool begun;
    if (begun) return;
    begun = true;
    HANDLE t = CreateThread(NULL, 0, up_run, NULL, 0, NULL);
    if (t) CloseHandle(t);
}
