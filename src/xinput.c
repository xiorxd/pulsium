#include "device.h"
#include "text.h"

#include <xinput.h>

typedef DWORD(WINAPI *GetBattery)(DWORD, BYTE, XINPUT_BATTERY_INFORMATION *);

static BOOL has_bluetooth_controller(const DeviceList *list)
{
    for (int i = 0; i < list->count; i++) {
        const Device *device = &list->items[i];
        if (device->connected && device->battery != BATTERY_UNKNOWN && wcsstr(device->name, L"Xbox"))
            return TRUE;
    }
    return FALSE;
}

void scan_xinput(DeviceList *list)
{
    static const int percents[] = {5, 25, 60, 100};
    HMODULE library;
    GetBattery get_battery;

    if (has_bluetooth_controller(list))
        return;
    library = LoadLibraryExW(L"xinput1_4.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library)
        return;
    get_battery = (GetBattery)(void *)GetProcAddress(library, "XInputGetBatteryInformation");

    for (DWORD slot = 0; get_battery && slot < XUSER_MAX_COUNT; slot++) {
        XINPUT_BATTERY_INFORMATION info;
        wchar_t id[ID_CHARS], name[NAME_CHARS];
        Device *device;

        if (get_battery(slot, BATTERY_DEVTYPE_GAMEPAD, &info) != ERROR_SUCCESS ||
            info.BatteryType == BATTERY_TYPE_DISCONNECTED || info.BatteryType == BATTERY_TYPE_WIRED)
            continue;

        wsprintfW(id, L"xinput:%u", slot);
        wsprintfW(name, text(TEXT_CONTROLLER), slot + 1);
        device = add_device(list, id, name);
        if (!device)
            break;
        device->kind = KIND_GAMEPAD;
        device->has_receiver = TRUE;
        device->connected = TRUE;
        if (info.BatteryType != BATTERY_TYPE_UNKNOWN && info.BatteryLevel <= BATTERY_LEVEL_FULL) {
            device->battery = percents[info.BatteryLevel];
            device->approximate = TRUE;
        }
    }
    FreeLibrary(library);
}
