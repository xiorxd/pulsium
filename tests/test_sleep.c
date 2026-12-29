#include "hid.h"
#include "settings.h"

#include <stdio.h>
#include <string.h>

#define ATK_PATH L"atk"
#define RAZER_PATH L"razer"

typedef struct {
    BOOL awake;
    BYTE level;
    int queries;
} Fake;

static Fake atk = {TRUE, 62, 0}, razer = {TRUE, 80, 0};
static Fake *opened;
static BYTE queued[HID_MAX_REPORT];
static int queued_length;
static int failures;

#define CHECK(condition)                                           \
    do {                                                           \
        if (!(condition)) {                                        \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            failures++;                                            \
        }                                                          \
    } while (0)

Device *add_device(DeviceList *list, const wchar_t *id, const wchar_t *name)
{
    Device *device = &list->items[list->count++];

    ZeroMemory(device, sizeof *device);
    lstrcpynW(device->id, id, ID_CHARS);
    lstrcpynW(device->name, name, NAME_CHARS);
    device->battery = BATTERY_UNKNOWN;
    return device;
}

BOOL hid_open(HidPort *port, const HidCollection *collection)
{
    ZeroMemory(port, sizeof *port);
    port->output_length = collection->output_length;
    opened = lstrcmpW(collection->path, ATK_PATH) ? &razer : &atk;
    queued_length = 0;
    return TRUE;
}

void hid_close(HidPort *port)
{
    (void)port;
}

BOOL hid_write(HidPort *port, const BYTE *report, int length)
{
    (void)port;
    (void)length;
    opened->queries++;
    queued_length = 0;
    ZeroMemory(queued, sizeof queued);
    if (!opened->awake)
        return TRUE;
    if (opened == &atk) {
        BYTE sum = 0;
        queued[0] = 0x08;
        queued[1] = report[1];
        queued[5] = 2;
        queued[6] = report[1] == 0x10 ? 1 : atk.level;
        queued[7] = report[1] == 0x10 ? 62 : 0;
        for (int i = 0; i < 16; i++)
            sum = (BYTE)(sum + queued[i]);
        queued[16] = (BYTE)(0x55 - sum);
        queued_length = 17;
    } else {
        queued[0] = 0x02;
        queued[1] = 0x02;
        queued[2] = 0x60;
        queued[10] = report[10];
        queued[11] = queued[12] = 1;
        queued[13] = report[10] == 0x21 ? razer.level : 0;
        queued_length = 64;
    }
    return TRUE;
}

int hid_read(HidPort *const *ports, int count, BYTE report[HID_MAX_REPORT], int *remaining_ms)
{
    int length = queued_length;

    (void)ports;
    (void)count;
    *remaining_ms -= length ? 1 : *remaining_ms;
    CopyMemory(report, queued, sizeof queued);
    queued_length = 0;
    return length;
}

BOOL hid_set_feature(HidPort *port, const BYTE *report, int length)
{
    (void)port;
    (void)report;
    (void)length;
    return FALSE;
}

int hid_get_feature(HidPort *port, BYTE report_id, BYTE report[HID_MAX_REPORT])
{
    (void)port;
    (void)report_id;
    (void)report;
    return 0;
}

int hid_get_input(HidPort *port, BYTE report_id, BYTE report[HID_MAX_REPORT])
{
    return hid_get_feature(port, report_id, report);
}

void hid_read_product(HidCollection *collection)
{
    lstrcpyW(collection->product, lstrcmpW(collection->path, ATK_PATH) ? L"Razer BlackShark V3"
                                                                     : L"Wireless mouse 8k dongle-L");
}

static HidCollections collections = {
    .count = 2,
    .items = {
        {.path = ATK_PATH, .device_id = L"TEST\\ATK", .vendor_id = 0x373B, .product_id = 0x1278,
         .usage_page = 0xFF02, .usage = 2, .input_length = 17, .output_length = 17, .output_id = 8},
        {.path = RAZER_PATH, .device_id = L"TEST\\RAZER", .vendor_id = 0x1532, .product_id = 0x057A,
         .usage_page = 0xFF14, .usage = 1, .input_length = 64, .output_length = 64, .output_id = 2},
    },
};

static DeviceList scan(int mode)
{
    DeviceList list = {0};

    scan_receivers(&list, &collections, mode);
    CHECK(list.count == 2);
    return list;
}

static void forget_test_devices(void)
{
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Pulsium\\Devices\\TEST|ATK");
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Pulsium\\Devices\\TEST|RAZER");
}

static BOOL is_named(const Device *device, const wchar_t *name)
{
    if (!lstrcmpW(device->name, name))
        return TRUE;
    printf("unexpected name: %ls\n", device->name);
    return FALSE;
}

static void test_name_survives_sleep(void)
{
    static const wchar_t model[] = L"ATK F1 V3 Ultimate+";
    DeviceList list = scan(SCAN_FULL);

    CHECK(is_named(&list.items[0], model) && list.items[0].connected && list.items[0].battery == 62);
    CHECK(!list.recheck);
    atk.awake = FALSE;
    list = scan(SCAN_FULL);
    CHECK(list.items[0].connected && list.recheck);
    for (int i = 0; i < 5; i++) {
        list = scan(SCAN_FULL);
        CHECK(!list.items[0].connected && list.recheck);
        CHECK(is_named(&list.items[0], model) && list.items[0].battery == 62);
    }
    atk.awake = TRUE;
    atk.level = 60;
    list = scan(SCAN_OFFLINE_ONLY);
    CHECK(is_named(&list.items[0], model) && list.items[0].connected && list.items[0].battery == 60);
}

static void test_recheck_leaves_awake_devices_alone(void)
{
    int queries = atk.queries;

    for (int i = 0; i < 10; i++)
        CHECK(scan(SCAN_OFFLINE_ONLY).items[0].connected);
    CHECK(atk.queries == queries);
}

static void test_headset_wakes_on_refresh(void)
{
    DeviceList list;
    int queries;

    razer.awake = FALSE;
    Sleep(3100);
    scan(SCAN_FORCED);
    Sleep(3100);
    list = scan(SCAN_FORCED);
    CHECK(!list.items[1].connected && list.items[1].battery == 80);
    razer.awake = TRUE;
    razer.level = 79;
    for (int i = 0; i < 4; i++) {
        Sleep(800);
        list = scan(SCAN_FORCED);
    }
    CHECK(list.items[1].connected && list.items[1].battery == 79);

    queries = razer.queries;
    scan(SCAN_FULL);
    CHECK(razer.queries == queries);
}

static void test_memory_is_saved(void)
{
    DeviceMemory memory;

    CHECK(load_device_memory(L"TEST\\ATK", &memory));
    CHECK(memory.model == 0x013E && memory.level == 60 && !lstrcmpW(memory.path, ATK_PATH));
}

int wmain(void)
{
    forget_test_devices();
    test_name_survives_sleep();
    test_recheck_leaves_awake_devices_alone();
    test_headset_wakes_on_refresh();
    test_memory_is_saved();
    forget_test_devices();
    puts(failures ? "FAILED" : "OK");
    return failures != 0;
}
