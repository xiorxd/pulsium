#ifndef PULSIUM_BAR_H
#define PULSIUM_BAR_H

#include "device.h"
#include "paint.h"
#include "settings.h"

typedef enum { REFRESH_IDLE, REFRESH_HOVERED, REFRESH_BUSY } RefreshState;

wchar_t kind_glyph(DeviceKind kind);
SIZE bar_measure(const DeviceList *devices, const Settings *settings, SIZE taskbar, UINT dpi);
void bar_draw(Canvas *canvas, POINT origin, const DeviceList *devices, const Settings *settings,
              SIZE taskbar, UINT dpi, RefreshState refresh);
RECT bar_refresh_area(const Settings *settings, SIZE bar, BOOL vertical, UINT dpi);

#endif
