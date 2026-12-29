#ifndef PULSIUM_CUSTOMIZE_H
#define PULSIUM_CUSTOMIZE_H

#include "device.h"

#define WM_CUSTOMIZE_OPENED (WM_APP + 10)
#define WM_CUSTOMIZE_CHANGED (WM_APP + 11)
#define WM_CUSTOMIZE_REFRESH (WM_APP + 12)
#define WM_CUSTOMIZE_EXIT (WM_APP + 13)

#define PULSIUM_VERSION L"1.3.0"
#define MAIN_WINDOW_CLASS L"PulsiumWindow"
#define CUSTOMIZE_WINDOW_CLASS L"PulsiumCustomize"

void launch_customize(void);
int run_customize(HINSTANCE instance);
void send_devices(HWND customize_window, const DeviceList *devices);

#endif
