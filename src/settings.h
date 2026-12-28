#ifndef PULSIUM_SETTINGS_H
#define PULSIUM_SETTINGS_H

#include "device.h"

typedef struct {
    DWORD interval_minutes;
    DWORD alert_percent;
    DWORD show_widget;
    wchar_t pinned[ID_CHARS];
} Settings;

void load_settings(Settings *settings);
void save_settings(const Settings *settings);
BOOL autostart_enabled(void);
void set_autostart(BOOL enabled);

#endif
