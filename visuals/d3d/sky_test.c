// For the release workflow: puts the StarryNight sky under a window as the program does, on a real Windows, resizes it and
// takes it away again. Writes what the screen showed to `sky.bmp`. Ends with 1 when a step fails.
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void vd_window(void *w);
void vd_fit(void);
int32_t vd_sky(int32_t on, uint32_t top, uint32_t foot, uint32_t star, uint32_t falling);

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_SIZE) vd_fit();
    return DefWindowProcW(w, m, a, b);
}
static void wait(DWORD ms) {
    MSG m;
    for (DWORD from = GetTickCount(); GetTickCount() - from < ms; Sleep(10))
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
}
static void save(HWND w, const char *file) {
    RECT r;
    GetClientRect(w, &r);
    POINT at = {0, 0};
    ClientToScreen(w, &at);
    int wide = r.right, high = r.bottom;
    HDC screen = GetDC(NULL), dc = CreateCompatibleDC(screen);
    BITMAPINFO i = {.bmiHeader = {sizeof(BITMAPINFOHEADER), wide, high, 1, 32, BI_RGB, 0, 0, 0, 0, 0}};
    void *bits = NULL;
    HBITMAP map = CreateDIBSection(dc, &i, DIB_RGB_COLORS, &bits, NULL, 0);
    SelectObject(dc, map);
    BitBlt(dc, 0, 0, wide, high, screen, at.x, at.y, SRCCOPY | CAPTUREBLT);
    DWORD size = (DWORD)wide * (DWORD)high * 4;
    BITMAPFILEHEADER h = {0x4d42, sizeof h + sizeof i.bmiHeader + size, 0, 0, sizeof h + sizeof i.bmiHeader};
    FILE *f = fopen(file, "wb");
    if (f) {
        fwrite(&h, sizeof h, 1, f);
        fwrite(&i.bmiHeader, sizeof i.bmiHeader, 1, f);
        fwrite(bits, 1, size, f);
        fclose(f);
    }
    DeleteObject(map);
    DeleteDC(dc);
    ReleaseDC(NULL, screen);
}
#define MUST(x) do { if (!(x)) { printf("failed: %s\n", #x); return 1; } printf("ok: %s\n", #x); fflush(stdout); } while (0)
int main(void) {
    WNDCLASSW c = {.lpfnWndProc = proc, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"sky"};
    RegisterClassW(&c);
    HWND w = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST, L"sky", L"sky", WS_POPUP | WS_VISIBLE, 0, 0, 800, 600, NULL, NULL, c.hInstance, NULL);
    MUST(w);
    vd_window(w);
    MUST(vd_sky(1, 0x000000, 0x142b44, 0xffffff, 0xffffff) == 1);
    wait(3300);
    save(w, "sky.bmp");
    SetWindowPos(w, NULL, 0, 0, 1000, 700, SWP_NOZORDER);
    wait(9000); // past a whole round of every star
    MUST(vd_sky(0, 0, 0, 0, 0) == 1);
    wait(200);
    MUST(vd_sky(1, 0x1e48a9, 0x62cff4, 0xffffff, 0xffffff) == 1);
    wait(500);
    return 0;
}
