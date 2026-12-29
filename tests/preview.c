#include "device.h"

Device *add_device(DeviceList *list, const wchar_t *id, const wchar_t *name)
{
    Device *device = &list->items[list->count++];

    ZeroMemory(device, sizeof *device);
    lstrcpynW(device->id, id, ID_CHARS);
    lstrcpynW(device->name, name, NAME_CHARS);
    device->battery = BATTERY_UNKNOWN;
    device->has_receiver = TRUE;
    return device;
}

static void sample(DeviceList *list, const wchar_t *name, DeviceKind kind, int battery,
                   BOOL connected, BOOL charging)
{
    Device *device = add_device(list, name, name);

    device->kind = kind;
    device->battery = battery;
    device->connected = connected;
    device->charging = charging;
}

void scan_devices(DeviceList *list, int mode)
{
    (void)mode;
    list->recheck = FALSE;
    list->count = 0;
    sample(list, L"ATK F1 Ultimate", KIND_MOUSE, 85, TRUE, FALSE);
    sample(list, L"MCHOSE G75 Pro", KIND_KEYBOARD, 15, TRUE, FALSE);
    sample(list, L"Razer BlackShark V2 Pro", KIND_HEADSET, 60, TRUE, TRUE);
    sample(list, L"Xbox Controller 1", KIND_GAMEPAD, 40, FALSE, FALSE);
}
