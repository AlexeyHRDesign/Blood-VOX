#include <windows.h>
#include <stdint.h>

// Render once into a premultiplied BGRA surface. White GDI text on black
// produces a grayscale coverage mask that can also serve as its alpha channel.
uint64_t vox_startup_splash(uint64_t owner) {
    HWND parent = (HWND)(uintptr_t)owner;
    MONITORINFO monitor = { sizeof(monitor) };
    if (!GetMonitorInfoW(MonitorFromWindow(parent, MONITOR_DEFAULTTOPRIMARY), &monitor))
        return 0;

    int dpi = GetDpiForWindow(parent);
    if (!dpi) dpi = 96;
    SIZE size = { MulDiv(240, dpi, 96), MulDiv(142, dpi, 96) };
    int logo_size = MulDiv(88, dpi, 96);
    HINSTANCE module = GetModuleHandleW(NULL);
    HICON logo = LoadImageW(module, MAKEINTRESOURCEW(1), IMAGE_ICON, logo_size, logo_size, 0);
    if (!logo) return 0;

    HDC dc = CreateCompatibleDC(NULL);
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = size.cx;
    info.bmiHeader.biHeight = -size.cy;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    uint32_t *pixels = NULL;
    HBITMAP bitmap = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0) : NULL;
    HFONT font = CreateFontW(-MulDiv(28, dpi, 96), 0, 0, 0, FW_SEMIBOLD,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");

    HWND splash = NULL;
    if (bitmap && font) {
        HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        HGDIOBJ old_font = SelectObject(dc, font);
        PatBlt(dc, 0, 0, size.cx, size.cy, BLACKNESS);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        RECT caption = {0, MulDiv(100, dpi, 96), size.cx, size.cy};
        DrawTextW(dc, L"BloodVox", -1, &caption, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        GdiFlush();
        for (int y = caption.top; y < size.cy; ++y) {
            for (int x = 0; x < size.cx; ++x) {
                uint32_t coverage = pixels[y * size.cx + x] & 0xff;
                pixels[y * size.cx + x] = coverage * 0x01010101u;
            }
        }
        DrawIconEx(dc, (size.cx - logo_size) / 2, MulDiv(4, dpi, 96),
            logo, logo_size, logo_size, 0, NULL, DI_NORMAL);

        splash = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW |
            WS_EX_NOACTIVATE | WS_EX_TOPMOST, L"STATIC", L"BloodVox", WS_POPUP,
            0, 0, size.cx, size.cy, NULL, NULL, module, NULL);
        if (splash) {
            RECT screen = monitor.rcMonitor;
            POINT position = {
                screen.left + (screen.right - screen.left - size.cx) / 2,
                screen.top + (screen.bottom - screen.top - size.cy) / 2
            };
            POINT source = {0, 0};
            BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            if (UpdateLayeredWindow(splash, NULL, &position, &size, dc, &source, 0, &blend, ULW_ALPHA))
                ShowWindow(splash, SW_SHOWNOACTIVATE);
            else {
                DestroyWindow(splash);
                splash = NULL;
            }
        }
        SelectObject(dc, old_font);
        SelectObject(dc, old_bitmap);
    }

    if (font) DeleteObject(font);
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
    DestroyIcon(logo);
    return (uint64_t)(uintptr_t)splash;
}
