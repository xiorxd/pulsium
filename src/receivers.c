#include "hid.h"
#include "models.h"
#include "settings.h"
#include "text.h"
#include "vendor.h"

#define ATTEMPTS 3
#define REPLY_TIMEOUT_MS 400
#define FEATURE_DELAY_MS 120
#define POLL_DELAY_MS 40
#define POLL_COUNT 6
#define HEADSET_INTERVAL_MS 55000
#define HEADSET_RETRY_MS 40000
#define FORCED_INTERVAL_MS 3000
#define TOLERATED_MISSES 1
#define SILENT_RETRY_MS 600000
#define SILENT_FAILURES 2
#define MAX_REMEMBERED 32

typedef struct {
    wchar_t id[ID_CHARS];
    wchar_t path[MAX_PATH];
    const Probe *probe;
    ULONGLONG time;
    int failures;
    unsigned failed_scan;
    BOOL known;
    BOOL answered;
    BOOL identified;
    int misses;
    uint16_t model;
    Reading reading;
    DeviceMemory saved;
} Remembered;

static Remembered remembered[MAX_REMEMBERED];
static int next_remembered;
static unsigned current_scan;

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

static BOOL read_device(const HidCollection *collection, Protocol protocol, Remembered *memory,
                        Reading *reading)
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
        if (answered && !memory->identified && protocol_has_step(protocol, STEP_MODEL) &&
            exchange(&port, protocol, STEP_MODEL, ATTEMPTS, &cable) == REPLY_VALID)
            reading->model = cable.model;

        if (protocol_has_step(protocol, STEP_REMOTE_OFF))
            exchange(&port, protocol, STEP_REMOTE_OFF, 1, &cable);
    }
    hid_close(&port);
    return answered;
}

static Reply poll_reply(HidPort *port, const Probe *probe, Reading *reading)
{
    BYTE report[HID_MAX_REPORT];

    for (int i = 0; i < POLL_COUNT; i++) {
        BOOL feature = probe->transport == SEND_FEATURE || probe->transport == GET_FEATURE;
        Reply reply;
        int length;

        if (probe->transport != GET_FEATURE && probe->transport != GET_INPUT)
            Sleep(POLL_DELAY_MS);
        length = feature ? hid_get_feature(port, probe->reply_id, report)
                         : hid_get_input(port, probe->reply_id, report);
        reply = length ? probe_parse(probe, report, length, reading) : REPLY_IGNORED;
        if (reply != REPLY_IGNORED || probe->transport == GET_FEATURE || probe->transport == GET_INPUT)
            return reply;
    }
    return REPLY_IGNORED;
}

static Reply await_reply(HidPort *port, const Probe *probe, Reading *reading)
{
    BYTE report[HID_MAX_REPORT];
    int remaining = probe->timeout_ms ? probe->timeout_ms : REPLY_TIMEOUT_MS;
    int length;

    while ((length = hid_read(&port, 1, report, &remaining)) > 0) {
        Reply reply = probe_parse(probe, report, length, reading);
        if (reply != REPLY_IGNORED)
            return reply;
    }
    return REPLY_IGNORED;
}

static Reply ask_once(HidPort *port, const Probe *probe, Reading *reading)
{
    BYTE request[PROBE_REPORT];
    int length = probe_request(probe, request);

    switch (probe->transport) {
    case SEND_OUTPUT:
        return hid_write(port, request, length) ? await_reply(port, probe, reading) : REPLY_IGNORED;
    case SEND_FEATURE_READ_INPUT:
        return hid_set_feature(port, request, length) || hid_write(port, request, length)
                   ? await_reply(port, probe, reading) : REPLY_IGNORED;
    case SEND_OUTPUT_POLL_INPUT:
        return hid_write(port, request, length) ? poll_reply(port, probe, reading) : REPLY_IGNORED;
    case SEND_FEATURE:
        return hid_set_feature(port, request, length) ? poll_reply(port, probe, reading) : REPLY_IGNORED;
    case LISTEN:
        return await_reply(port, probe, reading);
    default:
        return poll_reply(port, probe, reading);
    }
}

static Reply ask(HidPort *port, const Probe *probe, int attempts, Reading *reading)
{
    Reply reply = REPLY_IGNORED;

    if (probe->transport == LISTEN || probe->transport == GET_FEATURE || probe->transport == GET_INPUT)
        attempts = 1;
    for (int i = 0; i < attempts && reply == REPLY_IGNORED; i++)
        reply = ask_once(port, probe, reading);
    return reply;
}

static BOOL run_probe(HidPort *port, const Probe *probe, Remembered *memory, Reading *reading)
{
    Reading extra = {0};

    if (probe->link && ask(port, probe->link, 1, &extra) == REPLY_ASLEEP)
        return FALSE;
    if (ask(port, probe, probe->fallback ? 1 : ATTEMPTS, reading) != REPLY_VALID)
        return FALSE;
    if (probe->charge && ask(port, probe->charge, 1, &extra) == REPLY_VALID)
        reading->charging = extra.charging;
    if (probe->identify && !memory->identified && ask(port, probe->identify, 1, &extra) == REPLY_VALID)
        reading->model = extra.model;
    return TRUE;
}

static BOOL read_probed(const HidCollection *collection, const Model *model, Remembered *memory,
                        Reading *reading)
{
    HidPort port;
    BOOL answered = FALSE;

    if (hid_open(&port, collection)) {
        if (memory->probe)
            answered = run_probe(&port, memory->probe, memory, reading);
        for (const Probe *p = memory->probe ? NULL : model->probe; p && !answered; p = p->fallback) {
            answered = run_probe(&port, p, memory, reading);
            if (answered)
                memory->probe = p;
        }
    }
    hid_close(&port);
    return answered;
}

static Remembered *recall(const wchar_t *id)
{
    Remembered *entry;

    for (int i = 0; i < MAX_REMEMBERED; i++)
        if (!lstrcmpW(remembered[i].id, id))
            return &remembered[i];
    entry = &remembered[next_remembered];
    next_remembered = (next_remembered + 1) % MAX_REMEMBERED;
    ZeroMemory(entry, sizeof *entry);
    lstrcpynW(entry->id, id, ID_CHARS);
    if (load_device_memory(id, &entry->saved)) {
        entry->known = TRUE;
        entry->misses = TOLERATED_MISSES;
        entry->model = (uint16_t)entry->saved.model;
        entry->reading.percent = (int)entry->saved.level;
        lstrcpyW(entry->path, entry->saved.path);
    }
    return entry;
}

static BOOL is_present(const HidCollections *collections, const wchar_t *path)
{
    for (int i = 0; i < collections->count; i++)
        if (!lstrcmpW(collections->items[i].path, path))
            return TRUE;
    return FALSE;
}

static BOOL should_skip(const HidCollections *collections, const HidCollection *collection,
                        const Model *model, const Remembered *memory)
{
    if (memory->known)
        return lstrcmpW(memory->path, collection->path) && is_present(collections, memory->path);
    return model->quiet && memory->failures >= SILENT_FAILURES &&
           memory->failed_scan != current_scan &&
           GetTickCount64() - memory->time < SILENT_RETRY_MS;
}

static ULONGLONG minimum_interval(const Model *model, const Remembered *memory, int mode)
{
    if (!memory->time || model->kind != KIND_HEADSET)
        return 0;
    if (mode & SCAN_FORCED)
        return FORCED_INTERVAL_MS;
    return memory->answered ? HEADSET_INTERVAL_MS : HEADSET_RETRY_MS;
}

static void remember_reading(Remembered *memory, const HidCollection *collection, const Reading *reading)
{
    DeviceMemory current = {.level = memory->saved.level};

    memory->known = TRUE;
    memory->misses = 0;
    memory->failures = 0;
    memory->reading = *reading;
    if (reading->model) {
        memory->model = reading->model;
        memory->identified = TRUE;
    }
    lstrcpynW(memory->path, collection->path, MAX_PATH);

    current.model = memory->model;
    if (reading->percent >= 0)
        current.level = (DWORD)reading->percent;
    lstrcpyW(current.path, memory->path);
    if (current.model != memory->saved.model || current.level != memory->saved.level ||
        lstrcmpW(current.path, memory->saved.path)) {
        memory->saved = current;
        save_device_memory(memory->id, &current);
    }
}

static void remember_silence(Remembered *memory)
{
    memory->identified = FALSE;
    memory->misses++;
    if (memory->failed_scan != current_scan) {
        memory->failures++;
        memory->failed_scan = current_scan;
    }
}

static BOOL read_receiver(const HidCollection *collection, const Model *model, Remembered *memory,
                          int mode, Reading *reading)
{
    ULONGLONG elapsed = GetTickCount64() - memory->time;
    BOOL recent = elapsed < minimum_interval(model, memory, mode);
    BOOL settled = (mode & SCAN_OFFLINE_ONLY) && memory->answered;

    if (!recent && !settled) {
        memory->answered = model->protocol == PROTOCOL_PROBE
                               ? read_probed(collection, model, memory, reading)
                               : read_device(collection, model->protocol, memory, reading);
        memory->time = GetTickCount64();
        if (memory->answered)
            remember_reading(memory, collection, reading);
        else
            remember_silence(memory);
    }
    if (memory->known)
        *reading = memory->reading;
    return memory->answered || (memory->known && memory->misses <= TOLERATED_MISSES);
}

static BOOL contains(const wchar_t *text_value, const wchar_t *const *words, int count)
{
    wchar_t lower[NAME_CHARS];

    lstrcpynW(lower, text_value, NAME_CHARS);
    CharLowerW(lower);
    for (int i = 0; i < count; i++)
        if (wcsstr(lower, words[i]))
            return TRUE;
    return FALSE;
}

static DeviceKind kind_of(const HidCollection *collection, const Model *model)
{
    static const wchar_t *const keyboards[] = {
        L"keyboard", L"blackwidow", L"deathstalker", L"huntsman", L"joro", L"pro type", L"k57",
        L"k63", L"k65", L"k70", L"k100"
    };

    if (model->kind != KIND_OTHER)
        return model->kind;
    return contains(collection->product, keyboards, ARRAYSIZE(keyboards)) ? KIND_KEYBOARD : KIND_MOUSE;
}

static BOOL is_generic_word(const wchar_t *word)
{
    static const wchar_t dongle[] = L"dongle";
    static const wchar_t *const generic[] = {
        L"Dongle", L"Receiver", L"Wireless", L"2.4G", L"2.4GHz", L"2.4", L"USB", L"Mouse",
        L"Keyboard", L"Gaming", L"Device", L"HID", L"1K", L"4K", L"8K", L"Nano", L"NK", L"SLIPSTREAM", L"LIGHTSPEED"
    };

    if (CompareStringOrdinal(word, min(lstrlenW(word), 6), dongle, 6, TRUE) == CSTR_EQUAL)
        return TRUE;
    for (int i = 0; i < (int)ARRAYSIZE(generic); i++)
        if (!lstrcmpiW(word, generic[i]))
            return TRUE;
    return FALSE;
}

static void device_name(const HidCollection *collection, const Model *model, DeviceKind kind,
                        wchar_t name[NAME_CHARS])
{
    const wchar_t *brand = model->brand ? model->brand : L"";
    const wchar_t *cursor = model->name ? model->name : collection->product;
    wchar_t model_name[NAME_CHARS + 2] = L"";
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
            used += wsprintfW(model_name + used, used ? L" %s" : L"%s", word);
    }
    if (!used)
        lstrcpyW(model_name, text(kind == KIND_KEYBOARD  ? TEXT_KEYBOARD
                                  : kind == KIND_HEADSET ? TEXT_HEADSET
                                  : kind == KIND_GAMEPAD ? TEXT_GAMEPAD : TEXT_MOUSE));
    lstrcpynW(name, brand, NAME_CHARS);
    used = lstrlenW(name);
    if (used)
        name[used++] = L' ';
    lstrcpynW(name + used, model_name, NAME_CHARS - used);
}

static NameTable name_table(const Model *model)
{
    switch (model->protocol) {
    case PROTOCOL_COMPX:
        return NAMES_COMPX;
    case PROTOCOL_ATK_NORDIC54:
        return NAMES_NEARLINK;
    case PROTOCOL_MCHOSE_FEATURE:
    case PROTOCOL_MCHOSE_V3:
        return NAMES_MCHOSE;
    default:
        return model->names;
    }
}

static void resolve_name(const HidCollection *collection, const Model *model,
                         const Remembered *memory, DeviceKind kind, wchar_t name[NAME_CHARS])
{
    NameTable table = name_table(model);
    const char *found = find_model_name(table, memory->model);
    int used = 0;

    if (!found && table == model->names)
        found = find_model_name(table, collection->product_id);
    if (!found) {
        device_name(collection, model, kind, name);
        return;
    }
    if (table != NAMES_COMPX && table != NAMES_NEARLINK && model->brand)
        used = wsprintfW(name, L"%s ", model->brand);
    MultiByteToWideChar(CP_UTF8, 0, found, -1, name + used, NAME_CHARS - used);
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

static void scan_model(DeviceList *list, const HidCollections *collections, HidCollection *collection,
                       const Model *model, WORD *vendors, int first, int mode)
{
    Reading reading = {.percent = BATTERY_UNKNOWN};
    wchar_t id[ID_CHARS + 4], name[NAME_CHARS];
    Remembered *memory;
    Device *device;
    BOOL answered;

    lstrcpyW(id, collection->device_id);
    if (model->slot)
        wsprintfW(id + min(lstrlenW(id), ID_CHARS - 4), L"#%u", model->slot);
    memory = recall(id);
    if (already_answered(list, first, id) || should_skip(collections, collection, model, memory))
        return;

    if ((mode & SCAN_OFFLINE_ONLY) && model->quiet && !memory->known)
        return;

    answered = read_receiver(collection, model, memory, mode, &reading);
    if (!memory->answered && (memory->known || !model->quiet))
        list->recheck = TRUE;
    if (!answered && model->quiet && (!memory->known || model->bluetooth))
        return;

    hid_read_product(collection);
    resolve_name(collection, model, memory, kind_of(collection, model), name);
    device = add_device(list, id, name);
    if (!device)
        return;
    vendors[list->count - 1] = collection->vendor_id;
    device->kind = kind_of(collection, model);
    device->has_receiver = !model->bluetooth;
    device->connected = answered;
    device->charging = answered && reading.charging;
    if (answered || memory->known)
        device->battery = reading.percent < 0 ? BATTERY_UNKNOWN : reading.percent;
}

void scan_receivers(DeviceList *list, HidCollections *collections, int mode)
{
    WORD vendors[MAX_DEVICES] = {0};
    BOOL drop[MAX_DEVICES] = {0};
    int first = list->count, kept = first;

    current_scan++;
    if (mode & SCAN_FORCED)
        for (int i = 0; i < MAX_REMEMBERED; i++)
            remembered[i].failures = 0;
    for (int i = 0; i < collections->count; i++) {
        HidCollection *collection = &collections->items[i];
        const Model *model = next_model(collection, NULL);

        while (model) {
            scan_model(list, collections, collection, model, vendors, first, mode);
            model = model->slot ? next_model(collection, model) : NULL;
        }
    }

    for (int i = first; i < list->count; i++)
        drop[i] = replaced_by_connected(list, vendors, first, i);
    for (int i = first; i < list->count; i++)
        if (!drop[i])
            list->items[kept++] = list->items[i];
    list->count = kept;
}
