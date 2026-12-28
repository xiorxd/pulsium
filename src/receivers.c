#include "hid.h"
#include "text.h"
#include "vendor.h"

#define VENDOR_ATK 0x373B
#define VENDOR_VXE 0x3554
#define VENDOR_ATK_KEYBOARD 0x320F
#define VENDOR_MCHOSE 0x3837
#define VENDOR_MCHOSE_REALTEK 0x5253
#define VENDOR_MCHOSE_KEYBOARD 0x41E4
#define VENDOR_MCHOSE_G7 0xA8A5
#define VENDOR_MCHOSE_A5 0x2023
#define VENDOR_REALTEK 0x0BDA
#define VENDOR_RAZER 0x1532

#define ATTEMPTS 3
#define REPLY_TIMEOUT_MS 400
#define FEATURE_DELAY_MS 120
#define RAZER_MIN_INTERVAL_MS 55000
#define MAX_REMEMBERED 8

typedef struct {
    WORD vendor_id;
    WORD product_id;
    WORD usage_page;
    WORD usage;
    WORD output_length;
    BYTE output_id;
    WORD feature_length;
    Protocol protocol;
    DeviceKind kind;
} Match;

typedef struct {
    wchar_t id[ID_CHARS];
    ULONGLONG time;
    BOOL answered;
    Reading reading;
} Remembered;

static const Match matches[] = {
    {VENDOR_ATK, 0, 0xFF02, 2, 17, 0x08, 0, PROTOCOL_COMPX, KIND_MOUSE},
    {VENDOR_VXE, 0, 0xFF02, 2, 17, 0x08, 0, PROTOCOL_COMPX, KIND_MOUSE},
    {VENDOR_ATK, 0, 0xFF05, 1, 64, 0x08, 0, PROTOCOL_ATK_NORDIC54, KIND_MOUSE},
    {VENDOR_ATK, 0, 0xFF1C, 0x92, 64, 0x04, 0, PROTOCOL_ATK_KEYBOARD, KIND_KEYBOARD},
    {VENDOR_ATK_KEYBOARD, 0x5088, 0xFF1C, 0x92, 0, 0x04, 0, PROTOCOL_ATK_KEYBOARD, KIND_KEYBOARD},
    {VENDOR_ATK_KEYBOARD, 0x5055, 0xFF1C, 0x92, 0, 0x04, 0, PROTOCOL_ATK_KEYBOARD, KIND_KEYBOARD},

    {VENDOR_MCHOSE, 0, 0xFF01, 0, 0, 0x4D, 0, PROTOCOL_MCHOSE_V3, KIND_MOUSE},
    {VENDOR_MCHOSE_REALTEK, 0, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE},
    {VENDOR_MCHOSE, 0, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE},
    {VENDOR_MCHOSE_KEYBOARD, 0x1102, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE},
    {VENDOR_REALTEK, 0x4762, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE},
    {VENDOR_MCHOSE, 0, 0xFF01, 0, 65, 0, 0, PROTOCOL_MCHOSE_G, KIND_MOUSE},
    {VENDOR_MCHOSE_G7, 0x2255, 0xFF01, 0, 65, 0, 0, PROTOCOL_MCHOSE_G, KIND_MOUSE},
    {VENDOR_MCHOSE_A5, 0, 0xFFFF, 0, 0, 0, 65, PROTOCOL_MCHOSE_A5, KIND_MOUSE},
    {VENDOR_MCHOSE_A5, 0, 0xFF01, 0, 0, 0, 65, PROTOCOL_MCHOSE_A5, KIND_MOUSE},
    {VENDOR_MCHOSE, 0, 0xFF80, 1, 0, 0x4D, 0, PROTOCOL_MCHOSE_KEYBOARD_V3, KIND_KEYBOARD},
    {VENDOR_MCHOSE, 0x3033, 0x0001, 0, 65, 0, 0, PROTOCOL_MCHOSE_KEYBOARD_V2, KIND_KEYBOARD},
    {VENDOR_MCHOSE, 0x201B, 0xFF02, 2, 20, 0x13, 0, PROTOCOL_MCHOSE_KEYBOARD, KIND_KEYBOARD},
    {VENDOR_MCHOSE_KEYBOARD, 0, 0xFF02, 2, 20, 0x13, 0, PROTOCOL_MCHOSE_KEYBOARD, KIND_KEYBOARD},
    {VENDOR_VXE, 0xFA09, 0xFF02, 2, 20, 0x13, 0, PROTOCOL_MCHOSE_KEYBOARD, KIND_KEYBOARD},

    {VENDOR_RAZER, 0x056E, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK_CABLE, KIND_HEADSET},
    {VENDOR_RAZER, 0x0A4E, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK_CABLE, KIND_HEADSET},
    {VENDOR_RAZER, 0x056B, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK_CABLE, KIND_HEADSET},
    {VENDOR_RAZER, 0, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK, KIND_HEADSET},
    {VENDOR_RAZER, 0x0565, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK, KIND_HEADSET},
    {VENDOR_RAZER, 0x0555, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_AIROHA, KIND_HEADSET},
    {VENDOR_RAZER, 0x053A, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_AIROHA, KIND_HEADSET},
    {VENDOR_RAZER, 0x054E, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_YSTECH, KIND_HEADSET},
    {VENDOR_RAZER, 0x0550, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_YSTECH, KIND_HEADSET},
    {VENDOR_RAZER, 0x0552, 0xFF00, 1, 64, 0x01, 0, PROTOCOL_RAZER_MACRONIX, KIND_HEADSET},
    {VENDOR_RAZER, 0x057D, 0xFF82, 1, 0, 0, 64, PROTOCOL_RAZER_FEATURE, KIND_HEADSET},
    {VENDOR_RAZER, 0x057C, 0xFF82, 1, 0, 0, 64, PROTOCOL_RAZER_FEATURE, KIND_HEADSET},
    {VENDOR_RAZER, 0x0A5B, 0xFF82, 1, 0, 0, 64, PROTOCOL_RAZER_FEATURE, KIND_HEADSET},
};

static const Match *find_match(const HidCollection *c)
{
    for (int i = 0; i < (int)ARRAYSIZE(matches); i++) {
        const Match *m = &matches[i];
        if (m->vendor_id == c->vendor_id && m->usage_page == c->usage_page &&
            (!m->product_id || m->product_id == c->product_id) &&
            (!m->usage || m->usage == c->usage) &&
            (!m->output_length || m->output_length == c->output_length) &&
            (!m->output_id || m->output_id == c->output_id) &&
            (m->feature_length ? c->feature_length >= m->feature_length : !c->feature_length ||
                                                                          m->output_id))
            return m;
    }
    return NULL;
}

static BOOL send_output(HidPort *port, Protocol protocol, const BYTE *request, int length)
{
    BYTE status[HID_MAX_REPORT];

    for (int attempt = 0; attempt < 5; attempt++) {
        if (!hid_write(port, request, length))
            return FALSE;
        if (protocol != PROTOCOL_RAZER_YSTECH || !hid_get_input(port, request[0], status) ||
            status[1] != 'F')
            return TRUE;
        Sleep(50);
    }
    return FALSE;
}

static Reply exchange(HidPort *port, Protocol protocol, Step step, int attempts, Reading *reading)
{
    BYTE request[VENDOR_REPORT], report[HID_MAX_REPORT];
    int length = build_request(protocol, step, request);

    for (int attempt = 0; attempt < attempts; attempt++) {
        Reply reply = REPLY_IGNORED;
        int remaining = REPLY_TIMEOUT_MS;

        if (protocol_uses_feature(protocol)) {
            if (!hid_set_feature(port, request, min(length, port->feature_length)))
                return REPLY_IGNORED;
            Sleep(FEATURE_DELAY_MS);
            length = hid_get_feature(port, request[0], report);
            reply = parse_reply(protocol, step, report, length, reading);
            length = build_request(protocol, step, request);
        } else {
            if (!send_output(port, protocol, request, length))
                return REPLY_IGNORED;
            while (reply == REPLY_IGNORED && remaining > 0) {
                int received = hid_read(&port, 1, report, &remaining);
                if (!received)
                    break;
                reply = parse_reply(protocol, step, report, received, reading);
            }
        }
        if (reply != REPLY_IGNORED)
            return reply;
    }
    return REPLY_IGNORED;
}

static void enter_app_mode(HidPort *port)
{
    static const BYTE request[] = {0x01, 0x40};
    BYTE report[HID_MAX_REPORT];
    int remaining = REPLY_TIMEOUT_MS;

    if (hid_write(port, request, sizeof request))
        while (hid_read(&port, 1, report, &remaining) && report[1] != 0x40)
            ;
}

static BOOL read_device(const HidCollection *collection, Protocol protocol, Reading *reading)
{
    HidPort port;
    BOOL answered = FALSE;
    Reading cable = {0};

    if (hid_open(&port, collection)) {
        if (protocol == PROTOCOL_RAZER_MACRONIX)
            enter_app_mode(&port);
        if (protocol_has_step(protocol, STEP_REMOTE_ON))
            exchange(&port, protocol, STEP_REMOTE_ON, 2, reading);

        answered = exchange(&port, protocol, STEP_BATTERY, ATTEMPTS, reading) == REPLY_VALID;
        if (answered && protocol_has_step(protocol, STEP_CHARGING) &&
            exchange(&port, protocol, STEP_CHARGING, 1, &cable) == REPLY_VALID)
            reading->charging = cable.charging;

        if (protocol_has_step(protocol, STEP_REMOTE_OFF))
            exchange(&port, protocol, STEP_REMOTE_OFF, 1, &cable);
    }
    hid_close(&port);
    return answered;
}

static BOOL read_razer(const HidCollection *collection, Protocol protocol, Reading *reading)
{
    static Remembered remembered[MAX_REMEMBERED];
    static int next;
    Remembered *entry = NULL;

    for (int i = 0; i < MAX_REMEMBERED; i++)
        if (!lstrcmpW(remembered[i].id, collection->device_id))
            entry = &remembered[i];
    if (entry && GetTickCount64() - entry->time < RAZER_MIN_INTERVAL_MS) {
        *reading = entry->reading;
        return entry->answered;
    }
    if (!entry) {
        entry = &remembered[next];
        next = (next + 1) % MAX_REMEMBERED;
        lstrcpynW(entry->id, collection->device_id, ID_CHARS);
    }
    entry->answered = read_device(collection, protocol, reading);
    entry->reading = *reading;
    entry->time = GetTickCount64();
    return entry->answered;
}

static const wchar_t *brand_of(const HidCollection *collection)
{
    switch (collection->vendor_id) {
    case VENDOR_RAZER:
        return L"Razer";
    case VENDOR_ATK:
    case VENDOR_ATK_KEYBOARD:
        return L"ATK";
    case VENDOR_VXE:
        return L"VXE";
    default:
        return L"MCHOSE";
    }
}

static BOOL is_generic_word(const wchar_t *word)
{
    static const wchar_t *const generic[] = {
        L"Dongle", L"Receiver", L"Wireless", L"2.4G", L"2.4GHz", L"2.4", L"USB", L"Mouse",
        L"Keyboard", L"Gaming", L"Device", L"HID", L"1K", L"4K", L"8K", L"Nano", L"NK"
    };

    for (int i = 0; i < (int)ARRAYSIZE(generic); i++)
        if (!lstrcmpiW(word, generic[i]))
            return TRUE;
    return FALSE;
}

static void device_name(const HidCollection *collection, DeviceKind kind, wchar_t name[NAME_CHARS])
{
    const wchar_t *brand = brand_of(collection);
    const wchar_t *cursor = collection->product;
    wchar_t model[NAME_CHARS] = L"";
    int used = 0;

    while (*cursor) {
        wchar_t word[NAME_CHARS];
        int length = 0;

        while (*cursor == L' ')
            cursor++;
        while (*cursor && *cursor != L' ')
            word[length++] = *cursor++;
        word[length] = L'\0';
        if (length && !is_generic_word(word) && lstrcmpiW(word, brand))
            used += wsprintfW(model + used, used ? L" %s" : L"%s", word);
    }
    if (!used)
        lstrcpyW(model, text(kind == KIND_KEYBOARD ? TEXT_KEYBOARD
                                                   : kind == KIND_HEADSET ? TEXT_HEADSET : TEXT_MOUSE));
    lstrcpynW(name, brand, NAME_CHARS);
    used = lstrlenW(name);
    name[used++] = L' ';
    lstrcpynW(name + used, model, NAME_CHARS - used);
}

static BOOL already_answered(const DeviceList *list, int first, const wchar_t *id)
{
    for (int i = first; i < list->count; i++)
        if (list->items[i].connected && !lstrcmpW(list->items[i].id, id))
            return TRUE;
    return FALSE;
}

static BOOL replaced_by_connected(const DeviceList *list, const WORD *vendors, int first, int index)
{
    const Device *device = &list->items[index];

    if (device->connected)
        return FALSE;
    for (int i = first; i < list->count; i++) {
        const Device *other = &list->items[i];
        if (i != index && vendors[i] == vendors[index] && other->kind == device->kind &&
            (other->connected || (i < index && !lstrcmpW(other->id, device->id))))
            return TRUE;
    }
    return FALSE;
}

void scan_receivers(DeviceList *list, const HidCollections *collections)
{
    WORD vendors[MAX_DEVICES] = {0};
    BOOL drop[MAX_DEVICES] = {0};
    int first = list->count, kept = first;

    for (int i = 0; i < collections->count; i++) {
        const HidCollection *collection = &collections->items[i];
        const Match *match = find_match(collection);
        Reading reading = {.percent = BATTERY_UNKNOWN};
        wchar_t name[NAME_CHARS];
        Device *device;
        BOOL answered;

        if (!match || already_answered(list, first, collection->device_id))
            continue;
        answered = collection->vendor_id == VENDOR_RAZER
                       ? read_razer(collection, match->protocol, &reading)
                       : read_device(collection, match->protocol, &reading);

        device_name(collection, match->kind, name);
        device = add_device(list, collection->device_id, name);
        if (!device)
            break;
        vendors[list->count - 1] = collection->vendor_id;
        device->kind = match->kind;
        device->has_receiver = TRUE;
        device->connected = answered;
        if (answered) {
            device->battery = reading.percent;
            device->charging = reading.charging;
        }
    }

    for (int i = first; i < list->count; i++)
        drop[i] = replaced_by_connected(list, vendors, first, i);
    for (int i = first; i < list->count; i++)
        if (!drop[i])
            list->items[kept++] = list->items[i];
    list->count = kept;
}
