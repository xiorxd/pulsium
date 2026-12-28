#ifndef PULSIUM_DEVICE_H
#define PULSIUM_DEVICE_H

#include <windows.h>

#define MAX_DEVICES 32
#define ID_CHARS 96
#define NAME_CHARS 64
#define BATTERY_UNKNOWN (-1)

typedef struct {
    wchar_t id[ID_CHARS];
    wchar_t name[NAME_CHARS];
    int battery;
    BOOL connected;
    BOOL charging;
    BOOL approximate;
} Device;

typedef struct {
    int count;
    Device items[MAX_DEVICES];
} DeviceList;

void scan_devices(DeviceList *list);
void scan_bluetooth(DeviceList *list);
void scan_logitech(DeviceList *list);
void scan_xinput(DeviceList *list);

Device *add_device(DeviceList *list, const wchar_t *id, const wchar_t *name);

#endif
