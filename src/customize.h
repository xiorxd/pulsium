#ifndef PULSIUM_CUSTOMIZE_H
#define PULSIUM_CUSTOMIZE_H

#include "device.h"

#define WM_CUSTOMIZE_OPENED (WM_APP + 10)
#define WM_CUSTOMIZE_CHANGED (WM_APP + 11)

#define PULSIUM_VERSION L"1.3.0"
#define MAIN_WINDOW_CLASS L"PulsiumWindow"

void launch_customize(void);
int run_customize(HINSTANCE instance);
void send_devices(HWND customize_window, const DeviceList *devices);

#endif
