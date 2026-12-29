#include "hid.h"
#include "hidpp.h"

#define LOGITECH_VENDOR 0x046D
#define MAX_PROFILES 16

typedef struct {
    HidPort ports[2];
    HidPort *open[2];
    int count;
} Link;

typedef struct {
    wchar_t id[ID_CHARS];
    HidppProfile profile;
    Device last;
    BOOL seen;
} CachedProfile;

static CachedProfile cache[MAX_PROFILES];
static int cache_next;

static CachedProfile *recall(const wchar_t *id)
{
    CachedProfile *entry;

    for (int i = 0; i < MAX_PROFILES; i++)
        if (!lstrcmpW(cache[i].id, id))
            return &cache[i];
    entry = &cache[cache_next];
    cache_next = (cache_next + 1) % MAX_PROFILES;
    ZeroMemory(entry, sizeof *entry);
    lstrcpynW(entry->id, id, ID_CHARS);
    return entry;
}

static bool send_report(void *ctx, const uint8_t *report, int length)
{
    Link *link = ctx;

    return hid_write(&link->ports[length == HIDPP_LONG_LEN], report, length);
}

static int receive_report(void *ctx, uint8_t report[HIDPP_LONG_LEN], int *remaining_ms)
{
    Link *link = ctx;
    BYTE buffer[HID_MAX_REPORT];
    int length = hid_read(link->open, link->count, buffer, remaining_ms);

    CopyMemory(report, buffer, (SIZE_T)min(length, HIDPP_LONG_LEN));
    return length;
}

static DeviceKind kind_of(uint8_t type)
{
    switch (type) {
    case 0:
    case 2:
        return KIND_KEYBOARD;
    case 3:
    case 4:
    case 5:
        return KIND_MOUSE;
    case 8:
        return KIND_HEADSET;
    default:
        return KIND_OTHER;
    }
}

static void remember(CachedProfile *entry, const Device *device)
{
    entry->last = *device;
    entry->seen = TRUE;
}

static void report_device(DeviceList *list, const HidppTransport *transport,
                          const wchar_t *endpoint, uint8_t index, HidppPresence presence)
{
    wchar_t id[ID_CHARS], name[NAME_CHARS];
    CachedProfile *entry;
    HidppProfile *profile;
    HidppBattery battery;
    Device *device;

    if (presence == HIDPP_ABSENT || presence == HIDPP_RECEIVER ||
        (presence == HIDPP_LEGACY && index == HIDPP_DIRECT))
        return;

    wsprintfW(id, L"%s#%u", endpoint, index);
    entry = recall(id);
    profile = &entry->profile;
    if (presence == HIDPP_ONLINE && !profile->ready) {
        HidppProfile fresh;
        hidpp_load_profile(transport, index, &fresh);
        if (!fresh.name[0]) {
            lstrcpyA(fresh.name, profile->name);
            fresh.type = profile->type;
        }
        *profile = fresh;
    }
    if (index == HIDPP_DIRECT && !profile->battery_index)
        return;
    if (index != HIDPP_DIRECT && !profile->name[0])
        hidpp_read_pairing(transport, index, profile);

    if (profile->name[0])
        MultiByteToWideChar(CP_UTF8, 0, profile->name, -1, name, NAME_CHARS);
    else
        wsprintfW(name, L"Logitech #%u", index);

    device = add_device(list, id, name);
    if (!device)
        return;
    device->has_receiver = TRUE;
    device->kind = profile->name[0] ? kind_of(profile->type) : KIND_OTHER;
    if (presence == HIDPP_OFFLINE) {
        profile->ready = false;
        list->recheck = TRUE;
        remember(entry, device);
        return;
    }
    device->connected = TRUE;
    if (presence == HIDPP_LEGACY ? hidpp_read_legacy_battery(transport, index, &battery)
                                 : hidpp_read_battery(transport, index, profile, &battery)) {
        device->connected = !battery.offline;
        device->battery = battery.offline ? BATTERY_UNKNOWN : battery.percent;
        device->charging = battery.charging;
        device->approximate = battery.approximate;
    }
    list->recheck |= !device->connected;
    remember(entry, device);
}

static CachedProfile *find_seen(const wchar_t *id)
{
    for (int i = 0; i < MAX_PROFILES; i++)
        if (cache[i].seen && !lstrcmpW(cache[i].id, id))
            return &cache[i];
    return NULL;
}

static BOOL reuse_connected(DeviceList *list, const wchar_t *endpoint, uint8_t index)
{
    wchar_t id[ID_CHARS];
    CachedProfile *entry;
    Device *device;

    wsprintfW(id, L"%s#%u", endpoint, index);
    entry = find_seen(id);
    if (!entry)
        return TRUE;
    if (!entry->last.connected)
        return FALSE;
    device = add_device(list, id, entry->last.name);
    if (device)
        *device = entry->last;
    return TRUE;
}

static BOOL is_channel(const HidCollection *collection, int length)
{
    return collection->vendor_id == LOGITECH_VENDOR && collection->usage_page >= 0xFF00 &&
           collection->input_length == length && collection->output_length == length;
}

static const HidCollection *find_short(const HidCollections *collections, const wchar_t *id)
{
    for (int i = 0; i < collections->count; i++)
        if (is_channel(&collections->items[i], HIDPP_SHORT_LEN) &&
            !lstrcmpW(collections->items[i].interface_id, id))
            return &collections->items[i];
    return NULL;
}

static void scan_endpoint(DeviceList *list, const HidCollection *long_channel,
                          const HidCollection *short_channel, int mode)
{
    Link link = {.count = 0};
    HidppTransport transport = {&link, false, send_report, receive_report};
    const wchar_t *id = long_channel->interface_id;
    BOOL pending[HIDPP_MAX_PAIRED + 1] = {0};
    BOOL quick = mode & SCAN_OFFLINE_ONLY, any = !quick, direct = !quick;

    if (quick) {
        direct = !reuse_connected(list, id, HIDPP_DIRECT);
        any = direct;
        for (uint8_t index = 1; index <= HIDPP_MAX_PAIRED; index++) {
            pending[index] = !reuse_connected(list, id, index);
            any |= pending[index];
        }
    }
    if (!any)
        return;

    for (int i = 0; i < 2; i++)
        if (hid_open(&link.ports[i], i ? long_channel : short_channel))
            link.open[link.count++] = &link.ports[i];
    transport.use_short = link.ports[0].file != INVALID_HANDLE_VALUE;

    if (link.ports[1].file != INVALID_HANDLE_VALUE) {
        HidppPresence presence = quick && !direct ? HIDPP_RECEIVER : hidpp_ping(&transport, HIDPP_DIRECT);
        if (presence == HIDPP_RECEIVER) {
            for (uint8_t index = 1; index <= HIDPP_MAX_PAIRED; index++)
                if (!quick || pending[index])
                    report_device(list, &transport, id, index, hidpp_ping(&transport, index));
        } else {
            report_device(list, &transport, id, HIDPP_DIRECT, presence);
        }
    }
    hid_close(&link.ports[0]);
    hid_close(&link.ports[1]);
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

void scan_logitech(DeviceList *list, const HidCollections *collections, int mode)
{
    int first = list->count;

    for (int i = 0; i < collections->count; i++) {
        const HidCollection *collection = &collections->items[i];
        if (is_channel(collection, HIDPP_LONG_LEN))
            scan_endpoint(list, collection, find_short(collections, collection->interface_id), mode);
    }
    drop_offline_duplicates(list, first);
}
