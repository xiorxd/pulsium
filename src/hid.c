#include "hid.h"

#include <initguid.h>
#include <devpropdef.h>
#include <devpkey.h>
#include <cfgmgr32.h>
#include <hidclass.h>
#include <hidsdi.h>
#include <setupapi.h>

#define WRITE_TIMEOUT_MS 300
#define TRACED_BYTES 96
#define VENDOR_USAGE_PAGES 0xFF00
#define RAZER_VENDOR 0x1532
#define RAZER_FEATURE_LENGTH 91

static HidTrace trace_line;

void hid_set_trace(HidTrace trace)
{
    trace_line = trace;
}

static void trace_report(const wchar_t *action, const BYTE *report, int length, BOOL success)
{
    wchar_t line[TRACED_BYTES * 3 + 32];
    int used;

    if (!trace_line)
        return;
    used = wsprintfW(line, L"    %s%s", action, success ? L"" : L" (x)");
    for (int i = 0; i < length && i < TRACED_BYTES; i++)
        used += wsprintfW(line + used, L" %02x", report[i]);
    trace_line(line);
}

static BOOL path_contains(const wchar_t *path, const wchar_t *part)
{
    wchar_t lower[MAX_PATH];

    lstrcpynW(lower, path, MAX_PATH);
    CharLowerW(lower);
    return wcsstr(lower, part) != NULL;
}

static BYTE first_output_id(PHIDP_PREPARSED_DATA data, const HIDP_CAPS *caps)
{
    HIDP_VALUE_CAPS value;
    HIDP_BUTTON_CAPS button;
    USHORT count = 1;

    if (caps->NumberOutputValueCaps) {
        HidP_GetValueCaps(HidP_Output, &value, &count, data);
        if (count)
            return value.ReportID;
    }
    count = 1;
    if (caps->NumberOutputButtonCaps) {
        HidP_GetButtonCaps(HidP_Output, &button, &count, data);
        if (count)
            return button.ReportID;
    }
    return 0;
}

static BOOL is_relevant(const HidCollection *item)
{
    BOOL pointer_or_keys = item->usage_page == 1 && (item->usage == 2 || item->usage == 6);
    BOOL gamepad = item->usage_page == 1 && (item->usage == 4 || item->usage == 5);

    if (item->bluetooth)
        return gamepad;
    if (item->vendor_id == RAZER_VENDOR && item->feature_length == RAZER_FEATURE_LENGTH)
        return TRUE;
    return !pointer_or_keys && item->usage_page != 0x0C && item->usage_page != 0x0D;
}

static BOOL describe(HidCollection *item)
{
    HANDLE file = CreateFileW(item->path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                              OPEN_EXISTING, 0, NULL);
    HIDD_ATTRIBUTES attributes = {.Size = sizeof attributes};
    PHIDP_PREPARSED_DATA data;
    HIDP_CAPS caps;
    BOOL usable = FALSE;

    if (file == INVALID_HANDLE_VALUE)
        return FALSE;
    if (HidD_GetAttributes(file, &attributes) && HidD_GetPreparsedData(file, &data)) {
        if (HidP_GetCaps(data, &caps) == HIDP_STATUS_SUCCESS) {
            item->vendor_id = attributes.VendorID;
            item->product_id = attributes.ProductID;
            item->usage_page = caps.UsagePage;
            item->usage = caps.Usage;
            item->input_length = caps.InputReportByteLength;
            item->output_length = caps.OutputReportByteLength;
            item->feature_length = caps.FeatureReportByteLength;
            item->output_id = first_output_id(data, &caps);
            usable = is_relevant(item);
        }
        HidD_FreePreparsedData(data);
    }
    CloseHandle(file);
    return usable;
}

void hid_read_product(HidCollection *collection)
{
    wchar_t product[128] = L"";
    HANDLE file;

    if (collection->product[0])
        return;
    file = CreateFileW(collection->path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                       OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return;
    HidD_GetProductString(file, product, sizeof product - sizeof *product);
    lstrcpynW(collection->product, product, NAME_CHARS);
    CloseHandle(file);
}

static BOOL locate(HidCollection *item, DEVINST node)
{
    DEVPROPTYPE type;
    DEVINST parent;
    GUID container;
    ULONG size = sizeof container;

    if (CM_Get_Parent(&parent, node, 0) != CR_SUCCESS ||
        CM_Get_Device_IDW(parent, item->interface_id, ID_CHARS - 8, 0) != CR_SUCCESS)
        return FALSE;
    lstrcpyW(item->device_id, item->interface_id);
    if (item->bluetooth)
        return CM_Get_DevNode_PropertyW(node, &DEVPKEY_Device_ContainerId, &type, (BYTE *)&container,
                                        &size, 0) == CR_SUCCESS &&
               StringFromGUID2(&container, item->device_id, ID_CHARS) > 0;
    if (wcsstr(item->interface_id, L"&MI_") && CM_Get_Parent(&parent, parent, 0) == CR_SUCCESS)
        CM_Get_Device_IDW(parent, item->device_id, ID_CHARS - 8, 0);
    return TRUE;
}

void hid_enumerate(HidCollections *collections)
{
    union {
        SP_DEVICE_INTERFACE_DETAIL_DATA_W data;
        BYTE raw[sizeof(DWORD) + MAX_PATH * sizeof(wchar_t)];
    } detail;
    SP_DEVICE_INTERFACE_DATA entry = {.cbSize = sizeof entry};
    SP_DEVINFO_DATA info = {.cbSize = sizeof info};
    HDEVINFO set = SetupDiGetClassDevsW(&GUID_DEVINTERFACE_HID, NULL, NULL,
                                        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);

    collections->count = 0;
    if (set == INVALID_HANDLE_VALUE)
        return;

    for (DWORD i = 0; collections->count < HID_MAX_COLLECTIONS &&
                      SetupDiEnumDeviceInterfaces(set, NULL, &GUID_DEVINTERFACE_HID, i, &entry); i++) {
        HidCollection *item = &collections->items[collections->count];

        detail.data.cbSize = sizeof detail.data;
        if (!SetupDiGetDeviceInterfaceDetailW(set, &entry, &detail.data, sizeof detail, NULL, &info) ||
            path_contains(detail.data.DevicePath, L"&ig_"))
            continue;
        ZeroMemory(item, sizeof *item);
        lstrcpynW(item->path, detail.data.DevicePath, MAX_PATH);
        item->bluetooth = path_contains(item->path, L"{00001812-") ||
                          path_contains(item->path, L"{00001124-");
        if (describe(item) && locate(item, info.DevInst))
            collections->count++;
    }
    SetupDiDestroyDeviceInfoList(set);
}

BOOL hid_open(HidPort *port, const HidCollection *collection)
{
    ZeroMemory(port, sizeof *port);
    port->file = INVALID_HANDLE_VALUE;
    if (!collection || collection->input_length > HID_MAX_REPORT ||
        collection->output_length > HID_MAX_REPORT || collection->feature_length > HID_MAX_REPORT)
        return FALSE;
    port->input_length = collection->input_length;
    port->output_length = collection->output_length;
    port->feature_length = collection->feature_length;
    port->io.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!port->io.hEvent)
        return FALSE;
    port->file = CreateFileW(collection->path, GENERIC_READ | GENERIC_WRITE,
                             FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                             OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (port->file == INVALID_HANDLE_VALUE && collection->feature_length)
        port->file = CreateFileW(collection->path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                 OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    return port->file != INVALID_HANDLE_VALUE;
}

void hid_close(HidPort *port)
{
    DWORD bytes;

    if (port->pending) {
        CancelIoEx(port->file, &port->io);
        GetOverlappedResult(port->file, &port->io, &bytes, TRUE);
    }
    if (port->file != INVALID_HANDLE_VALUE)
        CloseHandle(port->file);
    if (port->io.hEvent)
        CloseHandle(port->io.hEvent);
}

static BOOL start_read(HidPort *port)
{
    if (port->pending)
        return TRUE;
    if (!port->input_length)
        return FALSE;
    port->pending = ReadFile(port->file, port->buffer, port->input_length, NULL, &port->io) ||
                    GetLastError() == ERROR_IO_PENDING;
    return port->pending;
}

BOOL hid_write(HidPort *port, const BYTE *report, int length)
{
    BYTE padded[HID_MAX_REPORT] = {0};
    OVERLAPPED io = {0};
    DWORD written = 0;
    BOOL done;

    if (length > port->output_length)
        return FALSE;
    CopyMemory(padded, report, (SIZE_T)length);
    start_read(port);

    io.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!io.hEvent)
        return FALSE;
    done = WriteFile(port->file, padded, port->output_length, NULL, &io);
    if (done || GetLastError() == ERROR_IO_PENDING) {
        if (WaitForSingleObject(io.hEvent, WRITE_TIMEOUT_MS) != WAIT_OBJECT_0)
            CancelIoEx(port->file, &io);
        done = GetOverlappedResult(port->file, &io, &written, TRUE) && written;
    }
    CloseHandle(io.hEvent);
    if (!done)
        done = HidD_SetOutputReport(port->file, padded, port->output_length);
    trace_report(L">", padded, port->output_length, done);
    return done;
}

int hid_read(HidPort *const *ports, int count, BYTE report[HID_MAX_REPORT], int *remaining_ms)
{
    HANDLE events[MAXIMUM_WAIT_OBJECTS];
    ULONGLONG started = GetTickCount64();
    HidPort *port;
    DWORD bytes = 0, result;

    if (*remaining_ms <= 0)
        return 0;
    for (int i = 0; i < count; i++) {
        if (!start_read(ports[i]))
            return 0;
        events[i] = ports[i]->io.hEvent;
    }

    result = WaitForMultipleObjects((DWORD)count, events, FALSE, (DWORD)*remaining_ms);
    *remaining_ms -= (int)(GetTickCount64() - started);
    if (result >= WAIT_OBJECT_0 + (DWORD)count)
        return 0;

    port = ports[result - WAIT_OBJECT_0];
    port->pending = FALSE;
    if (!GetOverlappedResult(port->file, &port->io, &bytes, FALSE))
        return 0;
    CopyMemory(report, port->buffer, bytes);
    trace_report(L"<", report, (int)bytes, TRUE);
    return (int)bytes;
}

BOOL hid_set_feature(HidPort *port, const BYTE *report, int length)
{
    BYTE padded[HID_MAX_REPORT] = {0};
    BOOL done;

    if (length > port->feature_length)
        return FALSE;
    CopyMemory(padded, report, (SIZE_T)length);
    done = HidD_SetFeature(port->file, padded, port->feature_length);
    trace_report(L"F>", padded, port->feature_length, done);
    return done;
}

int hid_get_feature(HidPort *port, BYTE report_id, BYTE report[HID_MAX_REPORT])
{
    BOOL done;

    ZeroMemory(report, HID_MAX_REPORT);
    report[0] = report_id;
    done = HidD_GetFeature(port->file, report, port->feature_length);
    trace_report(L"F<", report, port->feature_length, done);
    return done ? port->feature_length : 0;
}

int hid_get_input(HidPort *port, BYTE report_id, BYTE report[HID_MAX_REPORT])
{
    BOOL done;

    ZeroMemory(report, HID_MAX_REPORT);
    report[0] = report_id;
    done = HidD_GetInputReport(port->file, report, port->input_length);
    trace_report(L"I<", report, port->input_length, done);
    return done ? port->input_length : 0;
}
