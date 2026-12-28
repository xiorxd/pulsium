#ifndef PULSIUM_WIDGET_H
#define PULSIUM_WIDGET_H

#include "device.h"
#include "settings.h"

void widget_update(HWND owner, UINT click_message, const DeviceList *devices,
                   const Settings *settings);

#endif
