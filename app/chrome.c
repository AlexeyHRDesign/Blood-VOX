#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <stdint.h>
#include <wchar.h>

typedef struct {
    HFONT font;
    HBRUSH background;
    HBRUSH highlight;
    HBRUSH border;
    HWND popup;
    COLORREF foreground;
    COLORREF accent;
    int dpi;
    int width;
} MenuAppearance;

static const wchar_t menu_property[] = L"VoxBlood.MenuAppearance";

static int scaled(int value, int dpi) {
    return MulDiv(value, dpi, 96);
}

static COLORREF from_rgb(uint32_t rgb) {
    return RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
}

// Windows owns popup placement, scrolling and input. Owner-draw covers only
// the rows, so give the native menu window its own matching non-client frame.
static _Thread_local MenuAppearance *opening_menu;

static void menu_frame(HWND window, HDC target, const MenuAppearance *style, BOOL row) {
    RECT bounds;
    if (!GetWindowRect(window, &bounds)) return;
    int w = bounds.right - bounds.left, h = bounds.bottom - bounds.top;
    int diameter = scaled(18, style->dpi);
    int edge = scaled(1, style->dpi);
    HRGN outline = CreateRoundRectRgn(0, 0, w + 1, h + 1, diameter, diameter);
    if (!outline) return;
    HRGN inner = CreateRoundRectRgn(edge, edge, w + 1 - edge, h + 1 - edge,
                                    diameter - 2 * edge, diameter - 2 * edge);
    HDC dc = target ? target : GetWindowDC(window);
    if (dc && inner) {
        RECT client;
        if (GetClientRect(window, &client)) {
            MapWindowPoints(window, NULL, (POINT *)&client, 2);
            OffsetRect(&client, -bounds.left, -bounds.top);
            if (row) {
                OffsetRgn(outline, -client.left, -client.top);
                OffsetRgn(inner, -client.left, -client.top);
            } else {
                int saved = SaveDC(dc);
                if (saved) {
                    ExcludeClipRect(dc, client.left, client.top, client.right, client.bottom);
                    FillRgn(dc, inner, style->background);
                    RestoreDC(dc, saved);
                }
            }
            CombineRgn(outline, outline, inner, RGN_DIFF);
            FillRgn(dc, outline, style->border);
        }
    }
    if (dc && !target) ReleaseDC(window, dc);
    if (inner) DeleteObject(inner);
    DeleteObject(outline);
}

static LRESULT CALLBACK menu_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp,
                                  UINT_PTR id, DWORD_PTR data) {
    MenuAppearance *style = (MenuAppearance *)data;
    if (msg == WM_NCDESTROY) {
        style->popup = NULL;
        RemoveWindowSubclass(window, menu_proc, id);
    }
    if (msg == WM_NCPAINT) {
        menu_frame(window, NULL, style, FALSE);
        return 0;
    }
    if (msg == WM_WINDOWPOSCHANGED && !(((WINDOWPOS *)lp)->flags & SWP_NOSIZE)) {
        WINDOWPOS *pos = (WINDOWPOS *)lp;
        int d = scaled(18, style->dpi);
        if (pos->cx > 0 && pos->cy > 0) {
            HRGN clip = CreateRoundRectRgn(0, 0, pos->cx + 1, pos->cy + 1, d, d);
            if (clip && !SetWindowRgn(window, clip, FALSE)) DeleteObject(clip);
        }
    }
    LRESULT result = DefSubclassProc(window, msg, wp, lp);
    if (msg == WM_PRINT && (lp & PRF_NONCLIENT)) menu_frame(window, (HDC)wp, style, FALSE);
    return result;
}

static LRESULT CALLBACK menu_open(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && opening_menu) {
        const CWPSTRUCT *event = (const CWPSTRUCT *)lp;
        if (event->message == WM_CREATE && GetClassLongW(event->hwnd, GCW_ATOM) == 32768) {
            if (SetWindowSubclass(event->hwnd, menu_proc, 1, (DWORD_PTR)opening_menu)) {
                opening_menu->popup = event->hwnd;
                COLORREF none = DWMWA_COLOR_NONE;
                DwmSetWindowAttribute(event->hwnd, DWMWA_BORDER_COLOR, &none, sizeof(none));
            }
            opening_menu = NULL;
        }
    }
    return CallNextHookEx(NULL, code, wp, lp);
}

uint32_t vox_menu_message(uint64_t owner, uint32_t message, uint64_t param) {
    MenuAppearance *style = GetPropW((HWND)(uintptr_t)owner, menu_property);
    if (!style || !param) return 0;
    int dpi = style->dpi;
    if (message == WM_MEASUREITEM) {
        MEASUREITEMSTRUCT *item = (void *)(uintptr_t)param;
        if (item->CtlType != ODT_MENU) return 0;
        item->itemWidth = style->width;
        item->itemHeight = scaled(34, dpi);
        return 1;
    }
    if (message == WM_DRAWITEM) {
        const DRAWITEMSTRUCT *item = (const void *)(uintptr_t)param;
        if (item->CtlType != ODT_MENU) return 0;
        HDC dc = item->hDC;
        int saved = SaveDC(dc);
        if (!saved) return 0;
        RECT row = item->rcItem;
        FillRect(dc, &row, style->background);
        if (item->itemState & ODS_SELECTED) {
            SelectObject(dc, style->highlight);
            SelectObject(dc, GetStockObject(NULL_PEN));
            int inset = scaled(3, dpi);
            int radius = scaled(12, dpi);
            int vertical = scaled(2, dpi);
            RoundRect(dc, row.left + inset, row.top + vertical, row.right - inset,
                row.bottom - vertical, radius, radius);
        }
        if (item->itemState & ODS_CHECKED) {
            HPEN pen = CreatePen(PS_SOLID, scaled(2, dpi), style->accent);
            if (pen) {
                HGDIOBJ previous = SelectObject(dc, pen);
                int x = row.left + scaled(12, dpi);
                int y = (row.top + row.bottom) / 2;
                MoveToEx(dc, x, y, NULL);
                LineTo(dc, x + scaled(4, dpi), y + scaled(4, dpi));
                LineTo(dc, x + scaled(11, dpi), y - scaled(4, dpi));
                SelectObject(dc, previous);
                DeleteObject(pen);
            }
        }
        SelectObject(dc, style->font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, style->foreground);
        row.left += scaled(33, dpi);
        row.right -= scaled(12, dpi);
        DrawTextW(dc, (const wchar_t *)item->itemData, -1, &row,
            DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        // The rounded corners extend into the first and last client rows.
        if (style->popup) menu_frame(style->popup, dc, style, TRUE);
        RestoreDC(dc, saved);
        return 1;
    }
    return 0;
}

int32_t vox_choose_menu(uint64_t owner_handle, const wchar_t *labels, uint32_t count,
                        int32_t selected, const RECT *anchor, const uint32_t *colors) {
    if (count == 0) return -1;
    HWND owner = (HWND)(uintptr_t)owner_handle;
    BOOL anchored = anchor->right > anchor->left;
    POINT origin = {anchor->left, anchor->bottom};
    TPMPARAMS placement = {sizeof(placement), *anchor};
    if (anchored) {
        MapWindowPoints(owner, NULL, &origin, 1);
        MapWindowPoints(owner, NULL, (POINT *)&placement.rcExclude, 2);
    } else if (!GetCursorPos(&origin)) {
        return -1;
    }

    HMENU menu = CreatePopupMenu();
    if (!menu) return -1;

    HMONITOR monitor = MonitorFromPoint(origin, MONITOR_DEFAULTTONEAREST);
    MONITORINFO display = {sizeof(display)};
    int dpi = GetDpiForWindow(owner);
    UINT dx = 96, dy = 96;
    if (!anchored && SUCCEEDED(GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dx, &dy))) dpi = dx;
    if (!dpi) dpi = 96;
    HIGHCONTRASTW contrast = {sizeof(contrast)};
    BOOL high_contrast = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0)
        && (contrast.dwFlags & HCF_HIGHCONTRASTON);
    MenuAppearance style = {0};
    style.dpi = dpi;
    style.foreground = from_rgb(colors[2]);
    style.accent = from_rgb(colors[3]);
    style.width = anchored ? anchor->right - anchor->left - scaled(14, dpi) : scaled(140, dpi);
    if (!high_contrast) {
        style.background = CreateSolidBrush(from_rgb(colors[0]));
        style.highlight = CreateSolidBrush(from_rgb(colors[1]));
        COLORREF panel = from_rgb(colors[0]);
        style.border = CreateSolidBrush(RGB(
            (5 * GetRValue(panel) + 3 * GetRValue(style.accent)) / 8,
            (5 * GetGValue(panel) + 3 * GetGValue(style.accent)) / 8,
            (5 * GetBValue(panel) + 3 * GetBValue(style.accent)) / 8));
        style.font = CreateFontW(-scaled(13, dpi), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
            DEFAULT_PITCH, L"Segoe UI");
    }

    BOOL styled = style.font && style.background && style.highlight &&
        SetPropW(owner, menu_property, &style);
    if (styled) {
        MENUINFO info = {sizeof(info), MIM_BACKGROUND};
        info.hbrBack = style.background;
        SetMenuInfo(menu, &info);
    }
    HDC dc = styled ? GetDC(owner) : NULL;
    HGDIOBJ previous = dc ? SelectObject(dc, style.font) : NULL;
    BOOL complete = TRUE;
    const wchar_t *label = labels;
    for (uint32_t i = 0; i < count; ++i) {
        int length = lstrlenW(label);
        SIZE text = {0};
        if (dc && GetTextExtentPoint32W(dc, label, length, &text)) {
            int needed = text.cx + scaled(47, dpi);
            if (needed > style.width) style.width = needed;
        }
        MENUITEMINFOW item = {sizeof(item)};
        item.fMask = MIIM_ID | MIIM_STATE | MIIM_STRING;
        item.wID = i + 1;
        item.fState = (int32_t)i == selected ? MFS_CHECKED : MFS_UNCHECKED;
        item.dwTypeData = (wchar_t *)label;
        if (styled) {
            item.fMask |= MIIM_FTYPE | MIIM_DATA;
            item.fType = MFT_OWNERDRAW;
            item.dwItemData = (ULONG_PTR)label;
        }
        if (!InsertMenuItemW(menu, i, TRUE, &item)) {
            complete = FALSE;
            break;
        }
        label += length + 1;
    }
    if (dc) {
        SelectObject(dc, previous);
        ReleaseDC(owner, dc);
    }
    if (GetMonitorInfoW(monitor, &display)) {
        int maximum = display.rcWork.right - display.rcWork.left - scaled(50, dpi);
        if (maximum > 0 && style.width > maximum) style.width = maximum;
    }
    UINT result = 0;
    if (complete) {
        if (anchored) {
            int gap = scaled(6, dpi);
            origin.y += gap;
            InflateRect(&placement.rcExclude, 0, gap);
        }
        SetForegroundWindow(owner);
        HHOOK hook = NULL;
        if (styled && style.border) {
            hook = SetWindowsHookExW(WH_CALLWNDPROC, menu_open, NULL, GetCurrentThreadId());
            if (hook) opening_menu = &style;
        }
        result = TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON |
            TPM_WORKAREA, origin.x, origin.y, owner, anchored ? &placement : NULL);
        if (hook) {
            opening_menu = NULL;
            UnhookWindowsHookEx(hook);
        }
        PostMessageW(owner, WM_NULL, 0, 0);
    }
    DestroyMenu(menu);
    if (style.popup) RemoveWindowSubclass(style.popup, menu_proc, 1);
    if (styled) RemovePropW(owner, menu_property);
    if (style.font) DeleteObject(style.font);
    if (style.background) DeleteObject(style.background);
    if (style.highlight) DeleteObject(style.highlight);
    if (style.border) DeleteObject(style.border);
    return (int32_t)result - 1;
}

uint32_t vox_native_corners(uint64_t handle) {
    HWND window = (HWND)(uintptr_t)handle;
    DWM_WINDOW_CORNER_PREFERENCE preference = DWMWCP_ROUND;
    if (FAILED(DwmSetWindowAttribute(window, DWMWA_WINDOW_CORNER_PREFERENCE,
            &preference, sizeof(preference)))) return 0;
    if (!SetPropW(window, L"VoxBlood.NativeCorners", (HANDLE)1)) return 0;
    LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
    SetWindowLongPtrW(window, GWL_STYLE, style | WS_THICKFRAME);
    COLORREF border = RGB(59, 45, 53);
    DwmSetWindowAttribute(window, DWMWA_BORDER_COLOR, &border, sizeof(border));
    SetWindowPos(window, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
        SWP_NOACTIVATE | SWP_FRAMECHANGED);
    return 1;
}

uint32_t vox_client_frame(uint64_t handle, uint64_t wparam, uint64_t param) {
    HWND window = (HWND)(uintptr_t)handle;
    if (!GetPropW(window, L"VoxBlood.NativeCorners") || !param) return 0;
    RECT *client = wparam ? &((NCCALCSIZE_PARAMS *)(uintptr_t)param)->rgrc[0]
        : (RECT *)(uintptr_t)param;
    if (IsZoomed(window)) {
        MONITORINFO monitor = {sizeof(monitor)};
        if (GetMonitorInfoW(MonitorFromRect(client, MONITOR_DEFAULTTONEAREST), &monitor)) {
            IntersectRect(client, client, &monitor.rcWork);
        }
    } else {
        InflateRect(client, -1, -1);
    }
    return 1;
}
