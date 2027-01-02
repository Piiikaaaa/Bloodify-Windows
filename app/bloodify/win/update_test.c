// Run by the release workflow, on Windows, before a version is published: a program that says it is version 0.0.0 fetches
// the newest release and lets it take its place. Exit code 0 when all of that works.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
static _Atomic int g_lang;
#include "update.h"

#define NEED(x) do { if (!(x)) { printf("failed: %s (%lu)\n", #x, GetLastError()); return 1; } printf("ok: %s\n", #x); fflush(stdout); } while (0)

int main(void) {
    up_wait_for_the_old();
    struct up_self u;
    NEED(up_newer("1.0.10", "1.0.9") && !up_newer("1.0.1", "1.0.1") && !up_newer("1.0.1", "1.0.2"));
    NEED(up_self(&u));
    wchar_t other[UP_LONG], exe[UP_LONG];
    _snwprintf_s(other, UP_LONG, _TRUNCATE, L"%ls\\somebody.old", u.dir);
    _snwprintf_s(exe, UP_LONG, _TRUNCATE, L"%ls\\Bloodify.exe", u.dir);
    if (!strcmp(u.version, "0.0.0")) {
        char latest[64];
        HANDLE f = CreateFileW(other, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        NEED(f != INVALID_HANDLE_VALUE);
        CloseHandle(f);
        NEED(up_latest(&u, latest));
        NEED(up_fetch(&u, latest));
        NEED(GetFileAttributesW(exe) == INVALID_FILE_ATTRIBUTES);
        // Takes the new version's place and starts this program again, as it does at a real start.
        NEED(up_apply(CreateMutexW(NULL, FALSE, L"Local\\bloodify-update-test")));
        NEED(GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES);
        NEED(up_self(&u) && strcmp(u.version, "0.0.0"));
        NEED(GetFileAttributesW(other) != INVALID_FILE_ATTRIBUTES);
        NEED(up_again());
        puts("update works");
    }
    return 0;
}
