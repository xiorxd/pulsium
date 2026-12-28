#include "device.h"

Device *add_device(DeviceList *list, const wchar_t *id, const wchar_t *name)
{
    Device *device;

    if (list->count == MAX_DEVICES)
        return NULL;
    device = &list->items[list->count++];
    ZeroMemory(device, sizeof *device);
    lstrcpynW(device->id, id, ID_CHARS);
    lstrcpynW(device->name, name, NAME_CHARS);
    device->battery = BATTERY_UNKNOWN;
    return device;
}

void scan_devices(DeviceList *list)
{
    list->count = 0;
    scan_logitech(list);
    scan_bluetooth(list);
    scan_xinput(list);
}
