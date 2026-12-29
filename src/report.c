#include "report.h"
#include "customize.h"
#include "hid.h"
#include "text.h"

#include <shellapi.h>

static HANDLE destination;

static void write_line(const wchar_t *line)
{
    char buffer[1536];
    DWORD written;
    int length = WideCharToMultiByte(CP_UTF8, 0, line, -1, buffer, sizeof buffer - 2, NULL, NULL);

    if (!length)
        return;
    buffer[length - 1] = '\r';
    buffer[length] = '\n';
    WriteFile(destination, buffer, (DWORD)length + 1, &written, NULL);
}

static void write_collections(void)
{
    HidCollections *collections = HeapAlloc(GetProcessHeap(), 0, sizeof *collections);

    if (!collections)
        return;
    hid_enumerate(collections);
    write_line(L"[HID]");
    for (int i = 0; i < collections->count; i++) {
        HidCollection *c = &collections->items[i];
        wchar_t line[256];

        hid_read_product(c);
        wsprintfW(line, L"%04x:%04x %04x:%04x in=%u out=%u feature=%u id=%02x%s \"%s\"",
                  c->vendor_id, c->product_id, c->usage_page, c->usage, c->input_length,
                  c->output_length, c->feature_length, c->output_id,
                  c->bluetooth ? L" bluetooth" : L"", c->product);
        write_line(line);
    }
    HeapFree(GetProcessHeap(), 0, collections);
}

void write_report(HANDLE output, BOOL detailed)
{
    DeviceList *list = HeapAlloc(GetProcessHeap(), 0, sizeof *list);

    if (!list)
        return;
    destination = output;
    if (detailed) {
        write_line(L"Pulsium " PULSIUM_VERSION);
        write_collections();
        write_line(L"[I/O]");
        hid_set_trace(write_line);
    }
    scan_devices(list, SCAN_FORCED);
    hid_set_trace(NULL);
    if (detailed)
        write_line(L"[Devices]");

    for (int i = 0; i < list->count; i++) {
        wchar_t status[STATUS_CHARS], line[NAME_CHARS + STATUS_CHARS + 4];
        format_status(&list->items[i], status);
        wsprintfW(line, L"%s: %s", list->items[i].name, status);
        write_line(line);
    }
    if (!list->count)
        write_line(text(TEXT_NO_DEVICES));
    HeapFree(GetProcessHeap(), 0, list);
}

static DWORD WINAPI report_thread(void *unused)
{
    wchar_t path[MAX_PATH + 32];
    DWORD length = GetTempPathW(MAX_PATH, path);
    HANDLE file;

    (void)unused;
    if (!length || length > MAX_PATH)
        return 0;
    lstrcatW(path, L"pulsium-report.txt");
    file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return 0;
    write_report(file, TRUE);
    CloseHandle(file);
    ShellExecuteW(NULL, L"open", path, NULL, NULL, SW_SHOWNORMAL);
    return 0;
}

void open_report(void)
{
    HANDLE thread = CreateThread(NULL, 0, report_thread, NULL, 0, NULL);

    if (thread)
        CloseHandle(thread);
}
