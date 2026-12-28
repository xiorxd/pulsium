#include "widget.h"
#include "text.h"

#define MAX_ITEMS 8
#define ITEM_GAP 12
#define EDGE_GAP 8
#define GLYPH_GAP 4
#define LOW_PERCENT 20

typedef struct {
    wchar_t glyph[2];
    wchar_t label[24];
    DWORD color;
    DWORD opacity;
    int glyph_width;
    int width;
    RECT area;
} Item;

static HWND widget, notify_target;
static UINT notify_message;
static HWINEVENTHOOK location_hook;
static SIZE widget_size;
static POINT widget_position;
static HWND taskbar, tray;

static BOOL light_theme(void)
{
    DWORD value = 0, size = sizeof value;

    RegGetValueW(HKEY_CURRENT_USER,
                 L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"SystemUsesLightTheme", RRF_RT_REG_DWORD, NULL, &value, &size);
    return value != 0;
}

static wchar_t glyph_for(DeviceKind kind)
{
    switch (kind) {
    case KIND_MOUSE:
        return 0xE962;
    case KIND_KEYBOARD:
        return 0xE765;
    case KIND_HEADSET:
        return 0xE7F6;
    case KIND_GAMEPAD:
        return 0xE7FC;
    default:
        return 0xE702;
    }
}

static int collect_items(const DeviceList *devices, Item items[MAX_ITEMS])
{
    BOOL light = light_theme();
    int count = 0;

    for (int i = 0; i < devices->count && count < MAX_ITEMS; i++) {
        const Device *device = &devices->items[i];
        Item *item = &items[count];

        if (!device->connected && !device->has_receiver)
            continue;
        ZeroMemory(item, sizeof *item);
        item->glyph[0] = glyph_for(device->kind);
        item->color = light ? 0x000000 : 0xFFFFFF;
        item->opacity = device->connected ? 255 : 120;
        if (device->battery == BATTERY_UNKNOWN)
            lstrcpyW(item->label, device->charging ? L"+" : L"–");
        else
            format_percent(device->battery, item->label);
        if (device->connected && device->charging) {
            item->color = light ? 0x0F7B0F : 0x6CCB5F;
            if (device->battery != BATTERY_UNKNOWN)
                lstrcatW(item->label, L"+");
        } else if (device->connected && device->battery != BATTERY_UNKNOWN &&
                   device->battery <= LOW_PERCENT) {
            item->color = light ? 0xC42B1C : 0xFF7B70;
        }
        count++;
    }
    if (!count) {
        ZeroMemory(items, sizeof *items);
        items[0].glyph[0] = 0xE996;
        lstrcpyW(items[0].label, L"–");
        items[0].color = light ? 0x000000 : 0xFFFFFF;
        items[0].opacity = 120;
        count = 1;
    }
    return count;
}

static int measure(HDC dc, HFONT font, const wchar_t *string)
{
    SIZE extent;

    SelectObject(dc, font);
    GetTextExtentPoint32W(dc, string, lstrlenW(string), &extent);
    return extent.cx;
}

static SIZE arrange(HDC dc, HFONT glyph_font, HFONT text_font, Item *items, int count,
                    SIZE bar, UINT dpi)
{
    BOOL vertical = bar.cy > bar.cx;
    int edge = MulDiv(EDGE_GAP, dpi, 96), gap = MulDiv(ITEM_GAP, dpi, 96);
    int spacing = MulDiv(GLYPH_GAP, dpi, 96), row = MulDiv(24, dpi, 96);
    SIZE size = {vertical ? bar.cx : edge, vertical ? row * count : bar.cy};

    for (int i = 0; i < count; i++) {
        Item *item = &items[i];
        item->glyph_width = measure(dc, glyph_font, item->glyph) + spacing;
        item->width = item->glyph_width + measure(dc, text_font, item->label);
        if (vertical) {
            int left = max(0, (bar.cx - item->width) / 2);
            SetRect(&item->area, left, row * i, bar.cx, row * (i + 1));
        } else {
            SetRect(&item->area, size.cx, 0, size.cx + item->width, bar.cy);
            size.cx += item->width + (i + 1 < count ? gap : edge);
        }
    }
    return size;
}

static void draw_item(HDC dc, HFONT glyph_font, HFONT text_font, const Item *item)
{
    const UINT format = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP;
    RECT area = item->area;

    SelectObject(dc, glyph_font);
    DrawTextW(dc, item->glyph, 1, &area, format);
    area.left += item->glyph_width;
    SelectObject(dc, text_font);
    DrawTextW(dc, item->label, -1, &area, format);
}

static void colorize(DWORD *pixels, SIZE size, const Item *items, int count)
{
    for (int i = 0; i < size.cx * size.cy; i++)
        pixels[i] = (pixels[i] & 0xFFFFFF) ? pixels[i] | 0xFF000000 : 0x01000000;

    for (int n = 0; n < count; n++) {
        const Item *item = &items[n];
        for (int y = item->area.top; y < item->area.bottom; y++) {
            for (int x = item->area.left; x < min(item->area.right, size.cx); x++) {
                DWORD *pixel = &pixels[y * size.cx + x];
                DWORD alpha = (*pixel >> 8 & 0xFF) * item->opacity / 255;
                DWORD result = max(alpha, 1) << 24;
                for (int shift = 0; shift <= 16; shift += 8)
                    result |= (item->color >> shift & 0xFF) * alpha / 255 << shift;
                *pixel = result;
            }
        }
    }
}

static HFONT create_font(int height, const wchar_t *face)
{
    return CreateFontW(-height, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                       ANTIALIASED_QUALITY, 0, face);
}

static void draw(const DeviceList *devices)
{
    Item items[MAX_ITEMS];
    int count = collect_items(devices, items);
    UINT dpi = GetDpiForWindow(taskbar);
    HDC dc = CreateCompatibleDC(NULL);
    HFONT glyph_font = create_font(MulDiv(16, dpi, 96), L"Segoe MDL2 Assets");
    HFONT text_font = create_font(MulDiv(12, dpi, 96), L"Segoe UI");
    HGDIOBJ original_font = SelectObject(dc, text_font);
    BITMAPINFO info = {.bmiHeader = {sizeof(BITMAPINFOHEADER), 0, 0, 1, 32, BI_RGB}};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    POINT origin = {0, 0};
    HBITMAP bitmap;
    DWORD *pixels;
    RECT bar;
    SIZE bar_size;

    GetClientRect(taskbar, &bar);
    bar_size.cx = bar.right;
    bar_size.cy = bar.bottom;
    widget_size = arrange(dc, glyph_font, text_font, items, count, bar_size, dpi);
    info.bmiHeader.biWidth = widget_size.cx;
    info.bmiHeader.biHeight = -widget_size.cy;
    bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);

    if (bitmap) {
        HGDIOBJ original_bitmap = SelectObject(dc, bitmap);
        SetTextColor(dc, RGB(255, 255, 255));
        SetBkMode(dc, TRANSPARENT);
        for (int i = 0; i < count; i++)
            draw_item(dc, glyph_font, text_font, &items[i]);
        GdiFlush();
        colorize(pixels, widget_size, items, count);
        UpdateLayeredWindow(widget, NULL, NULL, &widget_size, dc, &origin, 0, &blend, ULW_ALPHA);
        SelectObject(dc, original_bitmap);
        DeleteObject(bitmap);
    }
    SelectObject(dc, original_font);
    DeleteObject(glyph_font);
    DeleteObject(text_font);
    DeleteDC(dc);
}

static void place(BOOL force)
{
    RECT bar, notify;
    POINT position;

    GetClientRect(taskbar, &bar);
    if (tray && GetWindowRect(tray, &notify))
        MapWindowPoints(NULL, taskbar, (POINT *)&notify, 2);
    else
        SetRect(&notify, bar.right, bar.bottom, bar.right, bar.bottom);

    if (bar.bottom > bar.right) {
        position.x = 0;
        position.y = notify.top - widget_size.cy;
    } else {
        position.x = notify.left - widget_size.cx;
        position.y = 0;
    }
    if (force || position.x != widget_position.x || position.y != widget_position.y)
        SetWindowPos(widget, HWND_TOP, position.x, position.y, widget_size.cx, widget_size.cy,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
    widget_position = position;
}

static void CALLBACK on_location_change(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG object,
                                        LONG child, DWORD thread, DWORD time)
{
    (void)hook;
    (void)event;
    (void)child;
    (void)thread;
    (void)time;
    if (widget && object == OBJID_WINDOW && (hwnd == tray || hwnd == taskbar))
        place(FALSE);
}

static LRESULT CALLBACK widget_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        PostMessageW(notify_target, notify_message, 0, 0);
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_ARROW));
        return TRUE;
    case WM_NCDESTROY:
        if (location_hook)
            UnhookWinEvent(location_hook);
        location_hook = NULL;
        widget = NULL;
        break;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

static BOOL create_widget(void)
{
    static ATOM registered;
    HINSTANCE instance = GetModuleHandleW(NULL);
    DWORD process, thread;

    if (!registered) {
        WNDCLASSW window_class = {
            .lpfnWndProc = widget_proc,
            .hInstance = instance,
            .lpszClassName = L"PulsiumTaskbarWidget",
        };
        registered = RegisterClassW(&window_class);
    }
    taskbar = FindWindowW(L"Shell_TrayWnd", NULL);
    if (!taskbar)
        return FALSE;
    tray = FindWindowExW(taskbar, NULL, L"TrayNotifyWnd", NULL);
    widget = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                             L"PulsiumTaskbarWidget", L"Pulsium", WS_CHILD | WS_CLIPSIBLINGS,
                             0, 0, 1, 1, taskbar, NULL, instance, NULL);
    if (!widget)
        return FALSE;
    thread = GetWindowThreadProcessId(taskbar, &process);
    location_hook = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, NULL,
                                    on_location_change, process, thread, WINEVENT_OUTOFCONTEXT);
    return TRUE;
}

void widget_update(HWND owner, UINT click_message, const DeviceList *devices)
{
    if (!owner) {
        if (widget)
            DestroyWindow(widget);
        return;
    }
    notify_target = owner;
    notify_message = click_message;
    if (widget && !IsWindow(taskbar))
        DestroyWindow(widget);
    if (!widget && !create_widget())
        return;
    draw(devices);
    place(TRUE);
}
