#include "device.h"

#include <initguid.h>
#include <devpropdef.h>
#include <devpkey.h>
#include <cfgmgr32.h>

DEFINE_DEVPROPKEY(KEY_BLUETOOTH_BATTERY, 0x104EA319, 0x6EE2, 0x4701,
                  0xBD, 0x47, 0x8D, 0xDB, 0xF4, 0x25, 0xBB, 0xE5, 2);
DEFINE_DEVPROPKEY(KEY_IS_CONNECTED, 0x83DA6326, 0x97A6, 0x4088,
                  0x94, 0x53, 0xA1, 0x92, 0x3F, 0x57, 0x3B, 0x29, 15);

DEFINE_DEVPROPKEY(KEY_CLASS_OF_DEVICE, 0x2BD67D8B, 0x8BEB, 0x48D5,
                  0x87, 0xE0, 0x6C, 0xDA, 0x34, 0x28, 0x04, 0x0A, 10);

static BOOL read_property(DEVINST node, const DEVPROPKEY *key, DEVPROPTYPE expected,
                          void *buffer, ULONG size)
{
    DEVPROPTYPE type;

    return CM_Get_DevNode_PropertyW(node, key, &type, buffer, &size, 0) == CR_SUCCESS &&
           type == expected;
}

static wchar_t *list_nodes(const wchar_t *enumerator)
{
    const ULONG flags = CM_GETIDLIST_FILTER_ENUMERATOR | CM_GETIDLIST_FILTER_PRESENT;
    ULONG length = 0;
    wchar_t *ids;

    if (CM_Get_Device_ID_List_SizeW(&length, enumerator, flags) != CR_SUCCESS || length < 2)
        return NULL;
    ids = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, length * sizeof *ids);
    if (ids && CM_Get_Device_ID_ListW(enumerator, ids, length, flags) != CR_SUCCESS) {
        HeapFree(GetProcessHeap(), 0, ids);
        ids = NULL;
    }
    return ids;
}

static BOOL container_of(DEVINST node, wchar_t id[ID_CHARS])
{
    GUID container;

    return read_property(node, &DEVPKEY_Device_ContainerId, DEVPROP_TYPE_GUID,
                         &container, sizeof container) &&
           StringFromGUID2(&container, id, ID_CHARS) > 0;
}

static Device *find_device(DeviceList *list, const wchar_t *id)
{
    for (int i = 0; i < list->count; i++)
        if (!lstrcmpW(list->items[i].id, id))
            return &list->items[i];
    return NULL;
}

static DeviceKind kind_of(DEVINST node, const wchar_t *name)
{
    UINT32 device_class;

    if (wcsstr(name, L"Xbox") || wcsstr(name, L"Controller"))
        return KIND_GAMEPAD;
    if (read_property(node, &KEY_CLASS_OF_DEVICE, DEVPROP_TYPE_UINT32, &device_class,
                      sizeof device_class)) {
        UINT32 major = device_class >> 8 & 0x1F;
        if (major == 4)
            return KIND_HEADSET;
        if (major == 5 && (device_class & 0x40))
            return KIND_KEYBOARD;
        if (major == 5 && (device_class & 0x80))
            return KIND_MOUSE;
        if (major == 5)
            return KIND_GAMEPAD;
    }
    if (wcsstr(name, L"Mouse"))
        return KIND_MOUSE;
    if (wcsstr(name, L"Keyboard"))
        return KIND_KEYBOARD;
    return KIND_OTHER;
}

static void visit_node(DeviceList *list, const wchar_t *instance, BOOL root_pass)
{
    const wchar_t *suffix = wcschr(instance, L'\\');
    BOOL is_root = suffix && !_wcsnicmp(suffix + 1, L"DEV_", 4);
    wchar_t id[ID_CHARS];
    wchar_t name[NAME_CHARS * 2] = L"";
    DEVPROP_BOOLEAN connected = DEVPROP_FALSE;
    BYTE battery;
    Device *device;
    DEVINST node;

    if ((root_pass && !is_root) ||
        CM_Locate_DevNodeW(&node, (DEVINSTID_W)instance, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS ||
        !container_of(node, id))
        return;

    device = find_device(list, id);
    if (root_pass) {
        if (!device) {
            if (!read_property(node, &DEVPKEY_Device_FriendlyName, DEVPROP_TYPE_STRING,
                               name, sizeof name) || !name[0])
                return;
            device = add_device(list, id, name);
            if (device)
                device->kind = kind_of(node, name);
        }
        if (device && read_property(node, &KEY_IS_CONNECTED, DEVPROP_TYPE_BOOLEAN,
                                    &connected, sizeof connected) && connected)
            device->connected = TRUE;
        return;
    }

    if (device && device->connected && device->battery == BATTERY_UNKNOWN &&
        read_property(node, &KEY_BLUETOOTH_BATTERY, DEVPROP_TYPE_BYTE, &battery, sizeof battery) &&
        battery <= 100)
        device->battery = battery;
}

void scan_bluetooth(DeviceList *list)
{
    static const wchar_t *const enumerators[] = {L"BTHENUM", L"BTHLE"};
    wchar_t *nodes[ARRAYSIZE(enumerators)];

    for (int i = 0; i < (int)ARRAYSIZE(enumerators); i++)
        nodes[i] = list_nodes(enumerators[i]);

    for (int root_pass = 1; root_pass >= 0; root_pass--)
        for (int i = 0; i < (int)ARRAYSIZE(enumerators); i++)
            for (wchar_t *id = nodes[i]; id && *id; id += lstrlenW(id) + 1)
                visit_node(list, id, root_pass);

    for (int i = 0; i < (int)ARRAYSIZE(enumerators); i++)
        if (nodes[i])
            HeapFree(GetProcessHeap(), 0, nodes[i]);
}
