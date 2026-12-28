#include "paint.h"

#include <math.h>

#define PI 3.14159265f

static BOOL create_surface(HDC *dc, HBITMAP *bitmap, HGDIOBJ *old, DWORD **pixels, int width, int height)
{
    BITMAPINFO info = {.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB}};

    *dc = CreateCompatibleDC(NULL);
    *bitmap = CreateDIBSection(*dc, &info, DIB_RGB_COLORS, (void **)pixels, NULL, 0);
    if (!*bitmap)
        return FALSE;
    *old = SelectObject(*dc, *bitmap);
    return TRUE;
}

BOOL canvas_create(Canvas *canvas, int width, int height)
{
    ZeroMemory(canvas, sizeof *canvas);
    canvas->width = max(width, 1);
    canvas->height = max(height, 1);
    if (!create_surface(&canvas->dc, &canvas->bitmap, &canvas->old_bitmap, &canvas->pixels,
                        canvas->width, canvas->height) ||
        !create_surface(&canvas->mask_dc, &canvas->mask_bitmap, &canvas->old_mask, &canvas->mask,
                        canvas->width, canvas->height)) {
        canvas_destroy(canvas);
        return FALSE;
    }
    SetTextColor(canvas->mask_dc, RGB(255, 255, 255));
    SetBkMode(canvas->mask_dc, TRANSPARENT);
    return TRUE;
}

void canvas_destroy(Canvas *canvas)
{
    if (canvas->bitmap) {
        SelectObject(canvas->dc, canvas->old_bitmap);
        DeleteObject(canvas->bitmap);
    }
    if (canvas->mask_bitmap) {
        SelectObject(canvas->mask_dc, canvas->old_mask);
        DeleteObject(canvas->mask_bitmap);
    }
    if (canvas->dc)
        DeleteDC(canvas->dc);
    if (canvas->mask_dc)
        DeleteDC(canvas->mask_dc);
    ZeroMemory(canvas, sizeof *canvas);
}

static DWORD premultiply(DWORD color, int alpha)
{
    DWORD result = (DWORD)alpha << 24;

    for (int shift = 0; shift <= 16; shift += 8)
        result |= (color >> shift & 0xFF) * (DWORD)alpha / 255 << shift;
    return result;
}

void canvas_clear(Canvas *canvas, DWORD color, int alpha)
{
    DWORD value = premultiply(color, alpha);

    for (int i = 0; i < canvas->width * canvas->height; i++)
        canvas->pixels[i] = value;
}

static void blend(DWORD *pixel, DWORD color, int alpha)
{
    DWORD source, target = *pixel, result = 0;

    if (alpha <= 0)
        return;
    source = premultiply(color, min(alpha, 255));
    for (int shift = 0; shift <= 24; shift += 8) {
        DWORD value = (source >> shift & 0xFF) +
                      ((target >> shift & 0xFF) * (255 - (source >> 24)) + 127) / 255;
        result |= min(value, 255) << shift;
    }
    *pixel = result;
}

static float clamp_unit(float value)
{
    return value < 0 ? 0 : value > 1 ? 1 : value;
}

static float box_distance(const Box *box, float radius, float x, float y)
{
    float half_width = box->width / 2, half_height = box->height / 2;
    float dx = fabsf(x - box->x - half_width) - half_width + radius;
    float dy = fabsf(y - box->y - half_height) - half_height + radius;
    float outside_x = dx > 0 ? dx : 0, outside_y = dy > 0 ? dy : 0;
    float inside = dx > dy ? dx : dy;

    return sqrtf(outside_x * outside_x + outside_y * outside_y) + (inside < 0 ? inside : 0) - radius;
}

static RECT bounds(const Canvas *canvas, const Box *box)
{
    RECT area = {(int)box->x - 1, (int)box->y - 1, (int)(box->x + box->width) + 2,
                 (int)(box->y + box->height) + 2};

    area.left = max(area.left, 0);
    area.top = max(area.top, 0);
    area.right = min(area.right, canvas->width);
    area.bottom = min(area.bottom, canvas->height);
    return area;
}

static void paint_shape(Canvas *canvas, const Box *box, float radius, float thickness, DWORD color,
                        int alpha)
{
    RECT area = bounds(canvas, box);
    float limit = (box->width < box->height ? box->width : box->height) / 2;

    if (radius > limit)
        radius = limit;
    for (int y = area.top; y < area.bottom; y++) {
        for (int x = area.left; x < area.right; x++) {
            float distance = box_distance(box, radius, (float)x + 0.5f, (float)y + 0.5f);
            float coverage = clamp_unit(0.5f - distance);
            if (thickness > 0)
                coverage -= clamp_unit(0.5f - distance - thickness);
            blend(&canvas->pixels[y * canvas->width + x], color, (int)(coverage * (float)alpha + 0.5f));
        }
    }
}

void paint_box(Canvas *canvas, Box box, float radius, DWORD color, int alpha)
{
    paint_shape(canvas, &box, radius, 0, color, alpha);
}

void paint_frame(Canvas *canvas, Box box, float radius, float thickness, DWORD color, int alpha)
{
    paint_shape(canvas, &box, radius, thickness, color, alpha);
}

void paint_ring(Canvas *canvas, float x, float y, float radius, float thickness, float fraction,
                DWORD color, int alpha)
{
    Box box = {x - radius, y - radius, radius * 2, radius * 2};
    RECT area = bounds(canvas, &box);

    for (int row = area.top; row < area.bottom; row++) {
        for (int column = area.left; column < area.right; column++) {
            float dx = (float)column + 0.5f - x, dy = (float)row + 0.5f - y;
            float distance = sqrtf(dx * dx + dy * dy);
            float coverage = clamp_unit(radius - distance + 0.5f) -
                             clamp_unit(radius - thickness - distance + 0.5f);
            if (coverage > 0 && fraction < 1) {
                float angle = atan2f(dx, -dy) / (2 * PI);
                if (angle < 0)
                    angle += 1;
                coverage *= clamp_unit((fraction - angle) * 2 * PI * distance + 0.5f);
            }
            blend(&canvas->pixels[row * canvas->width + column], color,
                  (int)(coverage * (float)alpha + 0.5f));
        }
    }
}

static int text_coverage(int coverage, BOOL dark_ink)
{
    return dark_ink ? (coverage + coverage * coverage / 255) / 2 : coverage;
}

void paint_text(Canvas *canvas, HFONT font, const wchar_t *text, RECT area, UINT format, DWORD color,
                int alpha)
{
    RECT visible = area, whole = {0, 0, canvas->width, canvas->height};
    BOOL dark_ink = (color >> 16 & 0xFF) + 2 * (color >> 8 & 0xFF) + (color & 0xFF) < 512;
    HGDIOBJ previous;

    InflateRect(&visible, 8, 2);
    if (!text[0] || !IntersectRect(&visible, &visible, &whole))
        return;
    for (int y = visible.top; y < visible.bottom; y++)
        ZeroMemory(&canvas->mask[y * canvas->width + visible.left],
                   (SIZE_T)(visible.right - visible.left) * sizeof *canvas->mask);
    previous = SelectObject(canvas->mask_dc, font);
    DrawTextW(canvas->mask_dc, text, -1, &area, format | DT_NOPREFIX);
    GdiFlush();
    SelectObject(canvas->mask_dc, previous);
    for (int y = visible.top; y < visible.bottom; y++)
        for (int x = visible.left; x < visible.right; x++)
            blend(&canvas->pixels[y * canvas->width + x], color,
                  text_coverage((int)(canvas->mask[y * canvas->width + x] >> 8 & 0xFF), dark_ink) *
                      alpha / 255);
}

HFONT make_font(int height, int weight, const wchar_t *face)
{
    return CreateFontW(-height, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0,
                       face);
}

SIZE text_size(HDC dc, HFONT font, const wchar_t *text)
{
    HGDIOBJ previous = SelectObject(dc, font);
    SIZE extent = {0, 0};

    GetTextExtentPoint32W(dc, text, lstrlenW(text), &extent);
    SelectObject(dc, previous);
    return extent;
}

Box box_of(const RECT *rect)
{
    Box box = {(float)rect->left, (float)rect->top, (float)(rect->right - rect->left),
               (float)(rect->bottom - rect->top)};
    return box;
}
