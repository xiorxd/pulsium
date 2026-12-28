#include "icon.h"

#define COLOR_GOOD 0x1E8E3E
#define COLOR_MEDIUM 0xB06000
#define COLOR_LOW 0xD93025
#define COLOR_CHARGING 0x1A73E8
#define COLOR_IDLE 0x5F6368

static DWORD background_color(const Device *device)
{
    if (!device || !device->connected || device->battery == BATTERY_UNKNOWN)
        return COLOR_IDLE;
    if (device->charging)
        return COLOR_CHARGING;
    if (device->battery <= 20)
        return COLOR_LOW;
    return device->battery <= 50 ? COLOR_MEDIUM : COLOR_GOOD;
}

static HFONT fit_font(HDC dc, const wchar_t *label, int size)
{
    for (int height = size;; height--) {
        HFONT font = CreateFontW(-height, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                 ANTIALIASED_QUALITY, 0, L"Segoe UI");
        HGDIOBJ previous = SelectObject(dc, font);
        SIZE extent;

        GetTextExtentPoint32W(dc, label, lstrlenW(label), &extent);
        SelectObject(dc, previous);
        if (height <= 6 || (extent.cx <= size && height * 10 <= size * 8))
            return font;
        DeleteObject(font);
    }
}

static DWORD blend(DWORD base, DWORD coverage)
{
    DWORD result = 0xFF000000;

    for (int shift = 0; shift <= 16; shift += 8) {
        DWORD channel = base >> shift & 0xFF;
        result |= (channel + (255 - channel) * coverage / 255) << shift;
    }
    return result;
}

HICON create_battery_icon(const Device *device, int size)
{
    BITMAPINFO info = {.bmiHeader = {sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB}};
    BOOL has_level = device && device->connected && device->battery != BATTERY_UNKNOWN;
    DWORD base = background_color(device);
    RECT area = {0, 0, size, size};
    wchar_t label[8] = L"–";
    ICONINFO icon_info = {.fIcon = TRUE};
    HICON icon = NULL;
    DWORD *pixels;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP color = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);
    HBITMAP mask = CreateBitmap(size, size, 1, 1, NULL);

    if (dc && color && mask) {
        HGDIOBJ old_bitmap = SelectObject(dc, color);
        HFONT font;
        HGDIOBJ old_font;

        if (has_level)
            wsprintfW(label, L"%d", device->battery);
        font = fit_font(dc, label, size);
        old_font = SelectObject(dc, font);
        SetTextColor(dc, RGB(255, 255, 255));
        SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, label, -1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
        GdiFlush();

        for (int i = 0; i < size * size; i++)
            pixels[i] = blend(base, pixels[i] >> 8 & 0xFF);
        pixels[0] = pixels[size - 1] = pixels[size * (size - 1)] = pixels[size * size - 1] = 0;

        SelectObject(dc, old_font);
        SelectObject(dc, old_bitmap);
        DeleteObject(font);
        icon_info.hbmColor = color;
        icon_info.hbmMask = mask;
        icon = CreateIconIndirect(&icon_info);
    }
    if (mask)
        DeleteObject(mask);
    if (color)
        DeleteObject(color);
    if (dc)
        DeleteDC(dc);
    return icon;
}
