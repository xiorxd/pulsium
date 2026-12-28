#ifndef PULSIUM_PAINT_H
#define PULSIUM_PAINT_H

#include <windows.h>

typedef struct {
    HDC dc;
    HDC mask_dc;
    HBITMAP bitmap;
    HBITMAP mask_bitmap;
    HGDIOBJ old_bitmap;
    HGDIOBJ old_mask;
    DWORD *pixels;
    DWORD *mask;
    int width;
    int height;
} Canvas;

typedef struct {
    float x, y, width, height;
} Box;

BOOL canvas_create(Canvas *canvas, int width, int height);
void canvas_destroy(Canvas *canvas);
void canvas_clear(Canvas *canvas, DWORD color, int alpha);

void paint_box(Canvas *canvas, Box box, float radius, DWORD color, int alpha);
void paint_frame(Canvas *canvas, Box box, float radius, float thickness, DWORD color, int alpha);
void paint_ring(Canvas *canvas, float x, float y, float radius, float thickness, float fraction,
                DWORD color, int alpha);
void paint_text(Canvas *canvas, HFONT font, const wchar_t *text, RECT area, UINT format, DWORD color,
                int alpha);

HFONT make_font(int height, int weight, const wchar_t *face);
SIZE text_size(HDC dc, HFONT font, const wchar_t *text);
Box box_of(const RECT *rect);

#endif
