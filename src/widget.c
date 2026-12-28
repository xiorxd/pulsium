#include "widget.h"
#include "bar.h"

#define MINIMUM_TASKS_WIDTH 150
#define RESERVE_WINDOW_MS 1000
#define RESERVE_LIMIT 10

static HWND widget, notify_target;
static UINT notify_message;
static HWINEVENTHOOK location_hook;
static SIZE widget_size;
static const DeviceList *shown_devices;
static const Settings *shown_settings;
static RECT refresh_area;
static RefreshState refresh_state;
static int widget_offset;
static POINT widget_position;
static HWND taskbar, tray, tasks;

static int available_width(UINT dpi)
{
    RECT notify, buttons;
    POINT left = {0, 0};

    if (!tray || !GetWindowRect(tray, &notify))
        return 0;
    if (tasks && GetWindowRect(tasks, &buttons))
        left.x = buttons.left + MulDiv(MINIMUM_TASKS_WIDTH, dpi, 96);
    else
        left.x = notify.left / 2;
    return notify.left - left.x;
}

static void draw(const DeviceList *devices, const Settings *preferred)
{
    Settings fitted = *preferred;
    const Settings *settings = &fitted;
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UINT dpi = GetDpiForWindow(taskbar);
    POINT origin = {0, 0};
    Canvas canvas;
    RECT area;
    SIZE size;

    GetClientRect(taskbar, &area);
    size.cx = area.right;
    size.cy = area.bottom;
    widget_size = bar_measure(devices, settings, size, dpi);
    while (size.cx > size.cy && fitted.show_names && widget_size.cx > available_width(dpi)) {
        if (fitted.name_length > 6)
            fitted.name_length -= 2;
        else
            fitted.show_names = FALSE;
        widget_size = bar_measure(devices, settings, size, dpi);
    }
    widget_offset = MulDiv((int)settings->offset, dpi, 96);
    if (!canvas_create(&canvas, widget_size.cx, widget_size.cy))
        return;
    canvas_clear(&canvas, 0, 1);
    refresh_area = bar_refresh_area(settings, widget_size, size.cy > size.cx, dpi);
    bar_draw(&canvas, origin, devices, settings, size, dpi, refresh_state);
    GdiFlush();
    UpdateLayeredWindow(widget, NULL, NULL, &widget_size, canvas.dc, &origin, 0, &blend, ULW_ALPHA);
    canvas_destroy(&canvas);
}

static void resize_tasks(int right)
{
    RECT area;
    POINT edge = {right, 0};

    if (!tasks || !GetWindowRect(tasks, &area))
        return;
    MapWindowPoints(NULL, GetParent(tasks), (POINT *)&area, 2);
    MapWindowPoints(taskbar, GetParent(tasks), &edge, 1);
    if (edge.x > area.left && edge.x != area.right)
        SetWindowPos(tasks, NULL, 0, 0, edge.x - area.left, area.bottom - area.top,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
}

static void reserve_space(void)
{
    static ULONGLONG window_start;
    static int count;
    ULONGLONG now = GetTickCount64();
    RECT bar;

    GetClientRect(taskbar, &bar);
    if (bar.bottom > bar.right)
        return;
    if (now - window_start > RESERVE_WINDOW_MS) {
        window_start = now;
        count = 0;
    }
    if (count++ < RESERVE_LIMIT)
        resize_tasks(widget_position.x);
}

static void release_space(void)
{
    RECT bar, notify;

    if (!IsWindow(taskbar) || !tray || !GetClientRect(taskbar, &bar) || bar.bottom > bar.right ||
        !GetWindowRect(tray, &notify))
        return;
    MapWindowPoints(NULL, taskbar, (POINT *)&notify, 2);
    resize_tasks(notify.left);
}

static void place(BOOL force)
{
    RECT bar, notify;
    POINT position;

    GetClientRect(taskbar, &bar);
    if (tray && GetWindowRect(tray, &notify))
        MapWindowPoints(NULL, taskbar, (POINT *)&notify, 2);
    else
        SetRect(&notify, bar.right, bar.bottom, bar.right, bar.bottom);

    if (bar.bottom > bar.right) {
        position.x = 0;
        position.y = max(0, notify.top - widget_size.cy - widget_offset);
    } else {
        position.x = max(0, notify.left - widget_size.cx - widget_offset);
        position.y = 0;
    }
    if (force || position.x != widget_position.x || position.y != widget_position.y)
        SetWindowPos(widget, HWND_TOP, position.x, position.y, widget_size.cx, widget_size.cy,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
    widget_position = position;
    reserve_space();
}

static void CALLBACK on_location_change(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG object,
                                        LONG child, DWORD thread, DWORD time)
{
    (void)hook;
    (void)event;
    (void)child;
    (void)thread;
    (void)time;
    if (widget && object == OBJID_WINDOW && (hwnd == tray || hwnd == taskbar || hwnd == tasks))
        place(FALSE);
}

static void set_refresh_state(RefreshState state)
{
    if (refresh_state == state)
        return;
    refresh_state = state;
    if (widget && IsWindow(taskbar))
        draw(shown_devices, shown_settings);
}

static BOOL over_refresh(void)
{
    POINT point;

    GetCursorPos(&point);
    ScreenToClient(widget, &point);
    return PtInRect(&refresh_area, point);
}

static void track_pointer(void)
{
    TRACKMOUSEEVENT track = {sizeof track, TME_LEAVE, widget, 0};

    TrackMouseEvent(&track);
    if (refresh_state != REFRESH_BUSY)
        set_refresh_state(over_refresh() ? REFRESH_HOVERED : REFRESH_IDLE);
}

static LRESULT CALLBACK widget_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_MOUSEMOVE:
        track_pointer();
        return 0;
    case WM_MOUSELEAVE:
        if (refresh_state != REFRESH_BUSY)
            set_refresh_state(REFRESH_IDLE);
        return 0;
    case WM_LBUTTONUP:
        if (over_refresh())
            PostMessageW(notify_target, notify_message, WIDGET_REFRESH, 0);
        return 0;
    case WM_RBUTTONUP:
        if (shown_settings->right_click_menu)
            PostMessageW(notify_target, notify_message, WIDGET_MENU, 0);
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(NULL, over_refresh() ? (LPCWSTR)IDC_HAND : (LPCWSTR)IDC_ARROW));
        return TRUE;
    case WM_NCDESTROY:
        if (location_hook)
            UnhookWinEvent(location_hook);
        location_hook = NULL;
        widget = NULL;
        break;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

static BOOL create_widget(void)
{
    static ATOM registered;
    HINSTANCE instance = GetModuleHandleW(NULL);
    DWORD process, thread;

    if (!registered) {
        WNDCLASSW window_class = {
            .lpfnWndProc = widget_proc,
            .hInstance = instance,
            .lpszClassName = L"PulsiumTaskbarWidget",
        };
        registered = RegisterClassW(&window_class);
    }
    taskbar = FindWindowW(L"Shell_TrayWnd", NULL);
    if (!taskbar)
        return FALSE;
    tray = FindWindowExW(taskbar, NULL, L"TrayNotifyWnd", NULL);
    tasks = FindWindowExW(taskbar, NULL, L"ReBarWindow32", NULL);
    if (tasks)
        tasks = FindWindowExW(tasks, NULL, L"MSTaskSwWClass", NULL);
    widget = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                             L"PulsiumTaskbarWidget", L"Pulsium", WS_CHILD | WS_CLIPSIBLINGS,
                             0, 0, 1, 1, taskbar, NULL, instance, NULL);
    if (!widget)
        return FALSE;
    thread = GetWindowThreadProcessId(taskbar, &process);
    location_hook = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, NULL,
                                    on_location_change, process, thread, WINEVENT_OUTOFCONTEXT);
    return TRUE;
}

void widget_set_busy(BOOL busy)
{
    set_refresh_state(busy ? REFRESH_BUSY : widget && over_refresh() ? REFRESH_HOVERED : REFRESH_IDLE);
}

void widget_update(HWND owner, UINT click_message, const DeviceList *devices,
                   const Settings *settings)
{
    if (!owner) {
        if (widget) {
            DestroyWindow(widget);
            release_space();
        }
        return;
    }
    notify_target = owner;
    notify_message = click_message;
    shown_devices = devices;
    shown_settings = settings;
    if (widget && !IsWindow(taskbar))
        DestroyWindow(widget);
    if (!widget && !create_widget())
        return;
    draw(devices, settings);
    place(TRUE);
}
