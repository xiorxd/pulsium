#ifndef PULSIUM_WIDGET_H
#define PULSIUM_WIDGET_H

#include "device.h"
#include "settings.h"

enum { WIDGET_REFRESH = 1, WIDGET_MENU };

void widget_set_busy(BOOL busy);
void widget_update(HWND owner, UINT click_message, const DeviceList *devices,
                   const Settings *settings);

#endif
