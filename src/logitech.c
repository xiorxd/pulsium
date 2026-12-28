#include "device.h"
#include "hidpp.h"

#include <initguid.h>
#include <cfgmgr32.h>
#include <hidclass.h>
#include <hidsdi.h>
#include <setupapi.h>

#define LOGITECH_VENDOR 0x046D
#define MAX_ENDPOINTS 8
#define MAX_PROFILES 16
#define WRITE_TIMEOUT_MS 300

typedef struct {
    HANDLE file;
    OVERLAPPED io;
    BOOL pending;
    BYTE buffer[HIDPP_LONG_LEN];
} Channel;

typedef struct {
    wchar_t id[ID_CHARS];
    wchar_t short_path[MAX_PATH];
    wchar_t long_path[MAX_PATH];
} Endpoint;

typedef struct {
    wchar_t id[ID_CHARS];
    HidppProfile profile;
} CachedProfile;

static CachedProfile cache[MAX_PROFILES];
static int cache_next;

static HidppProfile *cached_profile(const wchar_t *id)
{
    CachedProfile *entry;

    for (int i = 0; i < MAX_PROFILES; i++)
        if (!lstrcmpW(cache[i].id, id))
            return &cache[i].profile;
    entry = &cache[cache_next];
    cache_next = (cache_next + 1) % MAX_PROFILES;
    ZeroMemory(entry, sizeof *entry);
    lstrcpynW(entry->id, id, ID_CHARS);
    return &entry->profile;
}

static BOOL open_channel(Channel *channel, const wchar_t *path)
{
    ZeroMemory(channel, sizeof *channel);
    channel->file = INVALID_HANDLE_VALUE;
    if (!path[0])
        return FALSE;
    channel->io.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!channel->io.hEvent)
        return FALSE;
    channel->file = CreateFileW(path, GENERIC_READ | GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    return channel->file != INVALID_HANDLE_VALUE;
}

static void close_channel(Channel *channel)
{
    DWORD bytes;

    if (channel->pending) {
        CancelIoEx(channel->file, &channel->io);
        GetOverlappedResult(channel->file, &channel->io, &bytes, TRUE);
    }
    if (channel->file != INVALID_HANDLE_VALUE)
        CloseHandle(channel->file);
    if (channel->io.hEvent)
        CloseHandle(channel->io.hEvent);
}

static BOOL start_read(Channel *channel)
{
    if (channel->pending)
        return TRUE;
    channel->pending = ReadFile(channel->file, channel->buffer, sizeof channel->buffer,
                                NULL, &channel->io) || GetLastError() == ERROR_IO_PENDING;
    return channel->pending;
}

static bool send_report(void *ctx, const uint8_t *report, int length)
{
    Channel *channels = ctx;
    Channel *channel = &channels[length == HIDPP_LONG_LEN];
    OVERLAPPED io = {0};
    DWORD written = 0;
    BOOL done;

    for (int i = 0; i < 2; i++)
        if (channels[i].file != INVALID_HANDLE_VALUE && !start_read(&channels[i]))
            return false;

    io.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!io.hEvent)
        return false;
    done = WriteFile(channel->file, report, (DWORD)length, NULL, &io);
    if (done || GetLastError() == ERROR_IO_PENDING) {
        if (WaitForSingleObject(io.hEvent, WRITE_TIMEOUT_MS) != WAIT_OBJECT_0)
            CancelIoEx(channel->file, &io);
        done = GetOverlappedResult(channel->file, &io, &written, TRUE);
    }
    CloseHandle(io.hEvent);
    return done && written;
}

static int receive_report(void *ctx, uint8_t report[HIDPP_LONG_LEN], int *remaining_ms)
{
    Channel *channels = ctx;
    Channel *waiting[2];
    HANDLE events[2];
    DWORD count = 0, bytes = 0, result;
    ULONGLONG started = GetTickCount64();

    for (int i = 0; i < 2; i++) {
        if (channels[i].file == INVALID_HANDLE_VALUE)
            continue;
        if (!start_read(&channels[i]))
            return 0;
        waiting[count] = &channels[i];
        events[count++] = channels[i].io.hEvent;
    }

    result = WaitForMultipleObjects(count, events, FALSE, (DWORD)*remaining_ms);
    *remaining_ms -= (int)(GetTickCount64() - started);
    if (result >= WAIT_OBJECT_0 + count)
        return 0;

    waiting[result]->pending = FALSE;
    if (!GetOverlappedResult(waiting[result]->file, &waiting[result]->io, &bytes, FALSE))
        return 0;
    CopyMemory(report, waiting[result]->buffer, bytes);
    return (int)bytes;
}

static BOOL is_bluetooth_path(const wchar_t *path)
{
    wchar_t lower[MAX_PATH];

    lstrcpynW(lower, path, MAX_PATH);
    CharLowerW(lower);
    return wcsstr(lower, L"{00001812-") || wcsstr(lower, L"{00001124-");
}

static int report_kind(const wchar_t *path)
{
    HANDLE file = CreateFileW(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                              OPEN_EXISTING, 0, NULL);
    HIDD_ATTRIBUTES attributes = {.Size = sizeof attributes};
    PHIDP_PREPARSED_DATA data;
    HIDP_CAPS caps;
    int kind = 0;

    if (file == INVALID_HANDLE_VALUE)
        return 0;
    if (HidD_GetAttributes(file, &attributes) && attributes.VendorID == LOGITECH_VENDOR &&
        HidD_GetPreparsedData(file, &data)) {
        if (HidP_GetCaps(data, &caps) == HIDP_STATUS_SUCCESS && caps.UsagePage >= 0xFF00 &&
            caps.InputReportByteLength == caps.OutputReportByteLength &&
            (caps.OutputReportByteLength == HIDPP_SHORT_LEN ||
             caps.OutputReportByteLength == HIDPP_LONG_LEN))
            kind = caps.OutputReportByteLength;
        HidD_FreePreparsedData(data);
    }
    CloseHandle(file);
    return kind;
}

static int find_endpoints(Endpoint endpoints[MAX_ENDPOINTS])
{
    union {
        SP_DEVICE_INTERFACE_DETAIL_DATA_W data;
        BYTE raw[sizeof(DWORD) + MAX_PATH * sizeof(wchar_t)];
    } detail;
    SP_DEVICE_INTERFACE_DATA item = {.cbSize = sizeof item};
    SP_DEVINFO_DATA info = {.cbSize = sizeof info};
    HDEVINFO set = SetupDiGetClassDevsW(&GUID_DEVINTERFACE_HID, NULL, NULL,
                                        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    int count = 0;

    if (set == INVALID_HANDLE_VALUE)
        return 0;

    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(set, NULL, &GUID_DEVINTERFACE_HID, i, &item); i++) {
        wchar_t parent_id[ID_CHARS];
        DEVINST parent;
        int kind, slot;

        detail.data.cbSize = sizeof detail.data;
        if (!SetupDiGetDeviceInterfaceDetailW(set, &item, &detail.data, sizeof detail, NULL, &info) ||
            is_bluetooth_path(detail.data.DevicePath))
            continue;
        kind = report_kind(detail.data.DevicePath);
        if (!kind || CM_Get_Parent(&parent, info.DevInst, 0) != CR_SUCCESS ||
            CM_Get_Device_IDW(parent, parent_id, ID_CHARS - 8, 0) != CR_SUCCESS)
            continue;

        for (slot = 0; slot < count; slot++)
            if (!lstrcmpW(endpoints[slot].id, parent_id))
                break;
        if (slot == MAX_ENDPOINTS)
            continue;
        if (slot == count) {
            ZeroMemory(&endpoints[count], sizeof endpoints[count]);
            lstrcpynW(endpoints[count++].id, parent_id, ID_CHARS);
        }
        lstrcpynW(kind == HIDPP_SHORT_LEN ? endpoints[slot].short_path : endpoints[slot].long_path,
                  detail.data.DevicePath, MAX_PATH);
    }
    SetupDiDestroyDeviceInfoList(set);
    return count;
}

static void report_device(DeviceList *list, const HidppTransport *transport,
                          const Endpoint *endpoint, uint8_t index, HidppPresence presence)
{
    wchar_t id[ID_CHARS], name[NAME_CHARS];
    HidppProfile *profile;
    HidppBattery battery;
    Device *device;

    if (presence != HIDPP_ONLINE && presence != HIDPP_OFFLINE)
        return;

    wsprintfW(id, L"%s#%u", endpoint->id, index);
    profile = cached_profile(id);
    if (presence == HIDPP_ONLINE && !profile->ready)
        hidpp_load_profile(transport, index, profile);
    if (index == HIDPP_DIRECT && !profile->battery_index)
        return;

    if (profile->name[0])
        MultiByteToWideChar(CP_UTF8, 0, profile->name, -1, name, NAME_CHARS);
    else
        wsprintfW(name, L"Logitech #%u", index);

    device = add_device(list, id, name);
    if (!device)
        return;
    if (presence == HIDPP_OFFLINE) {
        profile->ready = false;
        return;
    }
    device->connected = TRUE;
    if (hidpp_read_battery(transport, index, profile, &battery)) {
        device->battery = battery.percent;
        device->charging = battery.charging;
        device->approximate = battery.approximate;
    }
}

static void scan_endpoint(DeviceList *list, const Endpoint *endpoint)
{
    Channel channels[2];
    BOOL has_short = open_channel(&channels[0], endpoint->short_path);
    BOOL has_long = open_channel(&channels[1], endpoint->long_path);
    HidppTransport transport = {channels, has_short, send_report, receive_report};

    if (has_long) {
        HidppPresence presence = hidpp_ping(&transport, HIDPP_DIRECT);
        if (presence == HIDPP_RECEIVER) {
            for (uint8_t index = 1; index <= HIDPP_MAX_PAIRED; index++)
                report_device(list, &transport, endpoint, index, hidpp_ping(&transport, index));
        } else {
            report_device(list, &transport, endpoint, HIDPP_DIRECT, presence);
        }
    }
    close_channel(&channels[0]);
    close_channel(&channels[1]);
}

static void drop_offline_duplicates(DeviceList *list, int first)
{
    int kept = first;

    for (int i = first; i < list->count; i++) {
        BOOL duplicate = FALSE;
        for (int j = first; j < list->count && !list->items[i].connected; j++)
            if (list->items[j].connected && !lstrcmpW(list->items[i].name, list->items[j].name))
                duplicate = TRUE;
        if (!duplicate) {
            if (kept != i)
                list->items[kept] = list->items[i];
            kept++;
        }
    }
    list->count = kept;
}

void scan_logitech(DeviceList *list)
{
    static Endpoint endpoints[MAX_ENDPOINTS];
    int first = list->count;
    int count = find_endpoints(endpoints);

    for (int i = 0; i < count; i++)
        scan_endpoint(list, &endpoints[i]);
    drop_offline_duplicates(list, first);
}
