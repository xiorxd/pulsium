#ifndef PULSIUM_TEXT_H
#define PULSIUM_TEXT_H

#include "device.h"

typedef enum {
    TEXT_CONTROLLER,
    TEXT_PERCENT,
    TEXT_CHARGING,
    TEXT_CONNECTED,
    TEXT_DISCONNECTED,
    TEXT_NO_DEVICES,
    TEXT_SCANNING,
    TEXT_AUTOMATIC,
    TEXT_REFRESH,
    TEXT_ALERT,
    TEXT_OFF,
    TEXT_INTERVAL,
    TEXT_MINUTES,
    TEXT_AUTOSTART,
    TEXT_EXIT,
    TEXT_LOW_BATTERY,
    TEXT_COUNT
} TextId;

const wchar_t *text(TextId id);
void format_percent(int percent, wchar_t out[16]);
void format_status(const Device *device, wchar_t out[48]);

#endif
