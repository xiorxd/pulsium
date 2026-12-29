#ifndef PULSIUM_DEVICE_H
#define PULSIUM_DEVICE_H

#include <windows.h>

#define MAX_DEVICES 32
#define ID_CHARS 96
#define NAME_CHARS 64
#define BATTERY_UNKNOWN (-1)

typedef enum {
    KIND_OTHER,
    KIND_MOUSE,
    KIND_KEYBOARD,
    KIND_HEADSET,
    KIND_GAMEPAD
} DeviceKind;

typedef struct {
    wchar_t id[ID_CHARS];
    wchar_t name[NAME_CHARS];
    wchar_t original_name[NAME_CHARS];
    DeviceKind kind;
    DeviceKind detected_kind;
    int battery;
    BOOL connected;
    BOOL charging;
    BOOL approximate;
    BOOL has_receiver;
    BOOL hidden;
    DWORD order;
} Device;

typedef enum {
    SCAN_FULL = 0,
    SCAN_OFFLINE_ONLY = 1,
    SCAN_FORCED = 2
} ScanMode;

typedef struct {
    BOOL recheck;
    int count;
    Device items[MAX_DEVICES];
} DeviceList;

void scan_devices(DeviceList *list, int mode);
void scan_bluetooth(DeviceList *list);
void scan_xinput(DeviceList *list);

Device *add_device(DeviceList *list, const wchar_t *id, const wchar_t *name);

#endif
