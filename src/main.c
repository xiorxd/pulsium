#include "customize.h"
#include "device.h"
#include "icon.h"
#include "report.h"
#include "settings.h"
#include "text.h"
#include "widget.h"

#include <windowsx.h>
#include <shellapi.h>
#include <initguid.h>
#include <dbt.h>
#include <bluetoothapis.h>
#include <bthdef.h>

#define WM_TRAY (WM_APP + 1)
#define WM_SCAN_DONE (WM_APP + 2)
#define WM_WIDGET (WM_APP + 3)

#define DEVICE_SETTLE_MS 2000
#define DEVICE_FOLLOWUP_MS 12000
#define BUSY_FEEDBACK_MS 700
#define RETRY_MS 4000
#define RECHECK_MS 20000
#define RECHECK_TOLERANCE_MS 5000
#define USER_AWAY_MS 60000

enum { TIMER_PERIODIC = 1, TIMER_SETTLE, TIMER_FOLLOWUP, TIMER_BUSY, TIMER_RETRY, TIMER_RECHECK };

enum {
    CMD_REFRESH = 1,
    CMD_AUTOMATIC,
    CMD_AUTOSTART,
    CMD_WIDGET,
    CMD_REPORT,
    CMD_CUSTOMIZE,
    CMD_EXIT,
    CMD_ALERT = 100,
    CMD_INTERVAL = 200,
    CMD_DEVICE = 300
};

static const DWORD alert_choices[] = {0, 10, 20, 30};
static const DWORD interval_choices[] = {1, 5, 15, 30};

static HWND window, customize_window;
static UINT taskbar_created;
static Settings settings;
static DeviceList devices;
static DeviceList alerted, filled;
static BOOL scanned, scanning, rescan;
static int pending_mode;
static HICON tray_icon;
static HANDLE radio;
static HDEVNOTIFY radio_events;

static Device *find_by_id(DeviceList *list, const wchar_t *id)
{
    for (int i = 0; i < list->count; i++)
        if (!lstrcmpW(list->items[i].id, id))
            return &list->items[i];
    return NULL;
}

static const Device *displayed_device(void)
{
    const Device *lowest = settings.pinned[0] ? find_by_id(&devices, settings.pinned) : NULL;

    if (lowest)
        return lowest;
    for (int i = 0; i < devices.count; i++) {
        const Device *device = &devices.items[i];
        if (device->connected && device->battery != BATTERY_UNKNOWN &&
            (!lowest || device->battery < lowest->battery))
            lowest = device;
    }
    return lowest;
}

static void build_tooltip(wchar_t *tip, int capacity)
{
    int used = 0;

    tip[0] = L'\0';
    for (int pass = 1; pass >= 0; pass--) {
        for (int i = 0; i < devices.count; i++) {
            const Device *device = &devices.items[i];
            wchar_t status[STATUS_CHARS], line[NAME_CHARS + 64];
            int length;

            if (device->connected != pass)
                continue;
            format_status(device, status);
            length = wsprintfW(line, L"%s%s: %s", used ? L"\n" : L"", device->name, status);
            if (used + length >= capacity)
                return;
            lstrcpyW(tip + used, line);
            used += length;
        }
    }
    if (!used)
        lstrcpynW(tip, text(scanned ? TEXT_NO_DEVICES : TEXT_SCANNING), capacity);
}

static void update_tray(DWORD action)
{
    NOTIFYICONDATAW data = {
        .cbSize = sizeof data,
        .hWnd = window,
        .uID = 1,
        .uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP,
        .uCallbackMessage = WM_TRAY,
    };
    HICON previous = tray_icon;

    tray_icon = create_battery_icon(displayed_device(), GetSystemMetrics(SM_CXSMICON));
    data.hIcon = tray_icon;
    build_tooltip(data.szTip, ARRAYSIZE(data.szTip));

    if (!Shell_NotifyIconW(action, &data) && action == NIM_MODIFY)
        action = Shell_NotifyIconW(NIM_ADD, &data) ? NIM_ADD : NIM_MODIFY;
    if (action == NIM_ADD) {
        data.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, &data);
    }
    if (previous)
        DestroyIcon(previous);
}

static void update_display(void)
{
    update_tray(NIM_MODIFY);
    widget_update(settings.show_widget ? window : NULL, WM_WIDGET, &devices, &settings);
    if (customize_window && !IsWindow(customize_window))
        customize_window = NULL;
}

static void show_alert(const Device *device, TextId title)
{
    NOTIFYICONDATAW data = {
        .cbSize = sizeof data,
        .hWnd = window,
        .uID = 1,
        .uFlags = NIF_INFO,
        .dwInfoFlags = (title == TEXT_LOW_BATTERY ? NIIF_WARNING : NIIF_INFO) | NIIF_RESPECT_QUIET_TIME,
    };
    wchar_t status[STATUS_CHARS];

    format_status(device, status);
    lstrcpynW(data.szInfoTitle, text(title), ARRAYSIZE(data.szInfoTitle));
    wsprintfW(data.szInfo, L"%s: %s", device->name, status);
    Shell_NotifyIconW(NIM_MODIFY, &data);
}

static void check_full(const Device *device)
{
    Device *known = find_by_id(&filled, device->id);
    BOOL full = device->charging && device->battery >= 100;

    if (known && (!device->charging || device->battery < 95)) {
        *known = filled.items[--filled.count];
    } else if (full && !known && settings.alert_full) {
        add_device(&filled, device->id, device->name);
        show_alert(device, TEXT_FULL_BATTERY);
    }
}

static void check_alerts(void)
{
    for (int i = 0; i < devices.count; i++) {
        const Device *device = &devices.items[i];
        Device *known = find_by_id(&alerted, device->id);

        if (!device->connected || device->battery == BATTERY_UNKNOWN)
            continue;
        check_full(device);
        if (device->charging || device->battery > (int)settings.alert_percent) {
            if (known)
                *known = alerted.items[--alerted.count];
        } else if (settings.alert_percent && !known) {
            add_device(&alerted, device->id, device->name);
            show_alert(device, TEXT_LOW_BATTERY);
        }
    }
}

static DWORD WINAPI scan_thread(void *mode)
{
    DeviceList *list = HeapAlloc(GetProcessHeap(), 0, sizeof *list);

    if (list)
        scan_devices(list, (int)(INT_PTR)mode);
    if (!PostMessageW(window, WM_SCAN_DONE, 0, (LPARAM)list) && list)
        HeapFree(GetProcessHeap(), 0, list);
    return 0;
}

static void start_scan(int mode)
{
    HANDLE thread;

    if (scanning) {
        pending_mode = rescan ? (pending_mode & mode & SCAN_OFFLINE_ONLY) |
                                    ((pending_mode | mode) & SCAN_FORCED)
                              : mode;
        rescan = TRUE;
        return;
    }
    thread = CreateThread(NULL, 128 * 1024, scan_thread, (void *)(INT_PTR)mode, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (!thread)
        return;
    SetThreadPriority(thread, THREAD_PRIORITY_LOWEST);
    CloseHandle(thread);
    scanning = TRUE;
}

static void keep_last_levels(DeviceList *list)
{
    for (int i = 0; i < list->count; i++) {
        Device *device = &list->items[i];
        const Device *previous = find_by_id(&devices, device->id);
        if (!device->connected && device->battery == BATTERY_UNKNOWN && previous)
            device->battery = previous->battery;
    }
}

static BOOL user_is_away(void)
{
    LASTINPUTINFO last = {.cbSize = sizeof last};

    return GetLastInputInfo(&last) && GetTickCount() - last.dwTime > USER_AWAY_MS;
}

static void schedule_recheck(void)
{
    if (devices.recheck)
        SetCoalescableTimer(window, TIMER_RECHECK, RECHECK_MS, NULL, RECHECK_TOLERANCE_MS);
    else
        KillTimer(window, TIMER_RECHECK);
}

static void refresh_now(void)
{
    widget_set_busy(TRUE);
    SetTimer(window, TIMER_BUSY, BUSY_FEEDBACK_MS, NULL);
    SetTimer(window, TIMER_RETRY, RETRY_MS, NULL);
    start_scan(SCAN_FORCED);
}

static void finish_scan(DeviceList *list)
{
    scanning = FALSE;
    if (list) {
        keep_last_levels(list);
        apply_device_preferences(list);
        devices = *list;
        HeapFree(GetProcessHeap(), 0, list);
        scanned = TRUE;
        schedule_recheck();
        update_display();
        if (customize_window)
            send_devices(customize_window, &devices);
        check_alerts();
    }
    if (rescan) {
        rescan = FALSE;
        start_scan(pending_mode);
    }
}

static void schedule_periodic_scan(void)
{
    UINT period = settings.interval_minutes * 60000;

    SetCoalescableTimer(window, TIMER_PERIODIC, period, NULL, period / 10);
}

static void close_radio(void)
{
    if (radio_events)
        UnregisterDeviceNotification(radio_events);
    if (radio)
        CloseHandle(radio);
    radio_events = NULL;
    radio = NULL;
}

static void open_radio(void)
{
    BLUETOOTH_FIND_RADIO_PARAMS params = {sizeof params};
    DEV_BROADCAST_HANDLE filter = {.dbch_size = sizeof filter, .dbch_devicetype = DBT_DEVTYP_HANDLE};
    HBLUETOOTH_RADIO_FIND search;

    if (radio)
        return;
    search = BluetoothFindFirstRadio(&params, &radio);
    if (!search) {
        radio = NULL;
        return;
    }
    BluetoothFindRadioClose(search);
    filter.dbch_handle = radio;
    radio_events = RegisterDeviceNotificationW(window, &filter, DEVICE_NOTIFY_WINDOW_HANDLE);
    if (!radio_events)
        close_radio();
}

static void on_device_change(WPARAM event, const DEV_BROADCAST_HDR *header)
{
    const DEV_BROADCAST_HANDLE *source = (const DEV_BROADCAST_HANDLE *)header;
    BOOL from_radio = header && event != DBT_DEVNODES_CHANGED &&
                      header->dbch_devicetype == DBT_DEVTYP_HANDLE;

    if (from_radio && (event == DBT_DEVICEQUERYREMOVE || event == DBT_DEVICEREMOVECOMPLETE)) {
        close_radio();
    } else if (event == DBT_DEVNODES_CHANGED) {
        SetTimer(window, TIMER_SETTLE, DEVICE_SETTLE_MS, NULL);
    } else if (from_radio && event == DBT_CUSTOMEVENT &&
               IsEqualGUID(&source->dbch_eventguid, &GUID_BLUETOOTH_HCI_EVENT)) {
        SetTimer(window, TIMER_SETTLE, DEVICE_SETTLE_MS, NULL);
        SetTimer(window, TIMER_FOLLOWUP, DEVICE_FOLLOWUP_MS, NULL);
    }
}

static void append_device(HMENU menu, const Device *device, int index)
{
    wchar_t status[STATUS_CHARS], label[NAME_CHARS * 2 + 64];
    int used = 0;

    for (const wchar_t *c = device->name; *c; c++) {
        if (*c == L'&')
            label[used++] = L'&';
        label[used++] = *c;
    }
    format_status(device, status);
    wsprintfW(label + used, L"\t%s", status);
    AppendMenuW(menu, lstrcmpW(settings.pinned, device->id) ? MF_STRING : MF_STRING | MF_CHECKED,
                CMD_DEVICE + index, label);
}

static void append_choices(HMENU menu, TextId title, UINT base, const DWORD *choices, int count,
                           DWORD current)
{
    HMENU submenu = CreatePopupMenu();

    for (int i = 0; i < count; i++) {
        wchar_t label[32];

        if (base == CMD_INTERVAL)
            wsprintfW(label, text(TEXT_MINUTES), choices[i]);
        else if (choices[i])
            format_percent((int)choices[i], label);
        else
            lstrcpyW(label, text(TEXT_OFF));
        AppendMenuW(submenu, choices[i] == current ? MF_CHECKED : MF_STRING, base + i, label);
    }
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)submenu, text(title));
}

static void pin_device(const wchar_t *id)
{
    lstrcpynW(settings.pinned, id, ID_CHARS);
    save_settings(&settings);
    update_tray(NIM_MODIFY);
}

static void run_command(UINT command, const DeviceList *shown)
{
    if (command >= CMD_DEVICE && command < CMD_DEVICE + (UINT)shown->count) {
        pin_device(shown->items[command - CMD_DEVICE].id);
    } else if (command >= CMD_INTERVAL && command < CMD_INTERVAL + ARRAYSIZE(interval_choices)) {
        settings.interval_minutes = interval_choices[command - CMD_INTERVAL];
        save_settings(&settings);
        schedule_periodic_scan();
    } else if (command >= CMD_ALERT && command < CMD_ALERT + ARRAYSIZE(alert_choices)) {
        settings.alert_percent = alert_choices[command - CMD_ALERT];
        save_settings(&settings);
        alerted.count = 0;
        check_alerts();
    } else if (command == CMD_AUTOMATIC) {
        pin_device(L"");
    } else if (command == CMD_REFRESH) {
        refresh_now();
    } else if (command == CMD_AUTOSTART) {
        set_autostart(!autostart_enabled());
    } else if (command == CMD_WIDGET) {
        settings.show_widget = !settings.show_widget;
        save_settings(&settings);
        update_display();
    } else if (command == CMD_CUSTOMIZE) {
        launch_customize();
    } else if (command == CMD_REPORT) {
        open_report();
    } else if (command == CMD_EXIT) {
        DestroyWindow(window);
    }
}

static void show_menu(int x, int y)
{
    static BOOL open;
    DeviceList shown = devices;
    HMENU menu;
    UINT command;

    if (open)
        return;
    open = TRUE;
    menu = CreatePopupMenu();

    for (int i = 0; i < shown.count; i++)
        append_device(menu, &shown.items[i], i);
    if (!shown.count)
        AppendMenuW(menu, MF_GRAYED, 0, text(scanned ? TEXT_NO_DEVICES : TEXT_SCANNING));
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, settings.pinned[0] ? MF_STRING : MF_CHECKED, CMD_AUTOMATIC, text(TEXT_AUTOMATIC));
    AppendMenuW(menu, MF_STRING, CMD_REFRESH, text(TEXT_REFRESH));
    AppendMenuW(menu, MF_STRING, CMD_CUSTOMIZE, text(TEXT_CUSTOMIZE));
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    append_choices(menu, TEXT_ALERT, CMD_ALERT, alert_choices, ARRAYSIZE(alert_choices),
                   settings.alert_percent);
    append_choices(menu, TEXT_INTERVAL, CMD_INTERVAL, interval_choices, ARRAYSIZE(interval_choices),
                   settings.interval_minutes);
    AppendMenuW(menu, settings.show_widget ? MF_CHECKED : MF_STRING, CMD_WIDGET, text(TEXT_WIDGET));
    AppendMenuW(menu, autostart_enabled() ? MF_CHECKED : MF_STRING, CMD_AUTOSTART, text(TEXT_AUTOSTART));
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, CMD_REPORT, text(TEXT_REPORT));
    AppendMenuW(menu, MF_STRING, CMD_EXIT, text(TEXT_EXIT));

    SetForegroundWindow(window);
    command = (UINT)TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON |
                                     GetSystemMetrics(SM_MENUDROPALIGNMENT), x, y, window, NULL);
    PostMessageW(window, WM_NULL, 0, 0);
    DestroyMenu(menu);
    open = FALSE;
    run_command(command, &shown);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_TRAY:
        if (LOWORD(lparam) == WM_CONTEXTMENU || LOWORD(lparam) == NIN_SELECT ||
            LOWORD(lparam) == NIN_KEYSELECT)
            show_menu(GET_X_LPARAM(wparam), GET_Y_LPARAM(wparam));
        return 0;
    case WM_WIDGET: {
        POINT point;
        if (wparam == WIDGET_REFRESH) {
            refresh_now();
            return 0;
        }
        GetCursorPos(&point);
        show_menu(point.x, point.y);
        return 0;
    }
    case WM_CUSTOMIZE_OPENED:
        customize_window = (HWND)wparam;
        if (scanned)
            send_devices(customize_window, &devices);
        return 0;
    case WM_CUSTOMIZE_CHANGED:
        load_settings(&settings);
        set_language(settings.language);
        schedule_periodic_scan();
        apply_device_preferences(&devices);
        if (scanned)
            update_display();
        return 0;
    case WM_SETTINGCHANGE:
    case WM_DISPLAYCHANGE:
        if (scanned)
            update_display();
        break;
    case WM_SCAN_DONE:
        finish_scan((DeviceList *)lparam);
        return 0;
    case WM_TIMER:
        if (wparam == TIMER_BUSY) {
            if (!scanning) {
                KillTimer(hwnd, TIMER_BUSY);
                widget_set_busy(FALSE);
            }
            return 0;
        }
        if (wparam == TIMER_RECHECK) {
            if (!user_is_away())
                start_scan(SCAN_OFFLINE_ONLY);
            return 0;
        }
        if (wparam == TIMER_RETRY) {
            KillTimer(hwnd, TIMER_RETRY);
            if (devices.recheck)
                start_scan(SCAN_OFFLINE_ONLY | SCAN_FORCED);
            return 0;
        }
        if (wparam != TIMER_PERIODIC)
            KillTimer(hwnd, wparam);
        open_radio();
        start_scan(SCAN_FULL);
        return 0;
    case WM_DEVICECHANGE:
        on_device_change(wparam, (const DEV_BROADCAST_HDR *)lparam);
        return TRUE;
    case WM_POWERBROADCAST:
        if (wparam == PBT_APMRESUMEAUTOMATIC) {
            SetTimer(hwnd, TIMER_SETTLE, DEVICE_SETTLE_MS, NULL);
            SetTimer(hwnd, TIMER_FOLLOWUP, DEVICE_FOLLOWUP_MS, NULL);
        }
        return TRUE;
    case WM_DESTROY: {
        NOTIFYICONDATAW data = {.cbSize = sizeof data, .hWnd = hwnd, .uID = 1};
        Shell_NotifyIconW(NIM_DELETE, &data);
        close_radio();
        widget_update(NULL, 0, NULL, NULL);
        PostQuitMessage(0);
        return 0;
    }
    }
    if (taskbar_created && message == taskbar_created) {
        update_tray(NIM_ADD);
        update_display();
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR arguments, int show)
{
    WNDCLASSW window_class = {
        .lpfnWndProc = window_proc,
        .hInstance = instance,
        .lpszClassName = MAIN_WINDOW_CLASS,
    };
    MSG message;

    (void)previous;
    (void)show;
    if (!lstrcmpiW(arguments, L"--list") || !lstrcmpiW(arguments, L"--report")) {
        write_report(GetStdHandle(STD_OUTPUT_HANDLE), !lstrcmpiW(arguments, L"--report"));
        return 0;
    }

    if (!lstrcmpiW(arguments, L"--settings"))
        return run_customize(instance);

    CreateMutexW(NULL, FALSE, L"Local\\PulsiumSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        launch_customize();
        return 0;
    }

    load_settings(&settings);
    set_language(settings.language);
    if (autostart_enabled())
        set_autostart(TRUE);

    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    RegisterClassW(&window_class);
    window = CreateWindowExW(WS_EX_TOOLWINDOW, window_class.lpszClassName, L"Pulsium", WS_POPUP,
                             0, 0, 0, 0, NULL, NULL, instance, NULL);
    if (!window)
        return 1;

    update_tray(NIM_ADD);
    open_radio();
    start_scan(SCAN_FULL);
    schedule_periodic_scan();

    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return (int)message.wParam;
}
