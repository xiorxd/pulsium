#include "device.h"
#include "hid.h"

static SRWLOCK scan_lock = SRWLOCK_INIT;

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
    HidCollections *collections = HeapAlloc(GetProcessHeap(), 0, sizeof *collections);

    AcquireSRWLockExclusive(&scan_lock);
    list->count = 0;
    if (collections) {
        hid_enumerate(collections);
        scan_receivers(list, collections);
        scan_logitech(list, collections);
        HeapFree(GetProcessHeap(), 0, collections);
    }
    scan_bluetooth(list);
    scan_xinput(list);
    ReleaseSRWLockExclusive(&scan_lock);
}
