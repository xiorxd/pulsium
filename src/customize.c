#include "customize.h"
#include "bar.h"
#include "paint.h"
#include "report.h"
#include "settings.h"
#include "text.h"

#include <commctrl.h>
#include <commdlg.h>
#include <stddef.h>
#include <windowsx.h>

#define DEVICES_MESSAGE 0x50554C53

#define WINDOW_WIDTH 820
#define WINDOW_HEIGHT 616
#define SIDEBAR_WIDTH 176
#define CONTENT_LEFT 200
#define CONTENT_WIDTH 596
#define PREVIEW_TOP 20
#define PREVIEW_HEIGHT 92
#define TITLE_TOP 124
#define CARD_TOP 160
#define ROW_HEIGHT 43
#define CARD_PADDING 16
#define DEVICE_ROW_HEIGHT 46
#define DEVICE_LIST_HEIGHT 238

#define ID_PAGE 100
#define ID_LIST 200
#define ID_NAME 201
#define ID_UP 202
#define ID_DOWN 203
#define ID_REFRESH 204
#define ID_TRAY_LOWEST 205
#define ID_TRAY_THIS 206
#define ID_KIND 210
#define ID_ROW 1000
#define ROW_STRIDE 8

typedef BOOL(WINAPI *InitControls)(const INITCOMMONCONTROLSEX *);
typedef BOOL(WINAPI *PickColor)(CHOOSECOLORW *);
typedef HRESULT(WINAPI *SetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
typedef HRESULT(WINAPI *SetTheme)(HWND, LPCWSTR, LPCWSTR);

typedef enum { PAGE_DEVICES, PAGE_LOOK, PAGE_CONTENT, PAGE_COLORS, PAGE_GENERAL, PAGE_COUNT } Page;
typedef enum { ROW_TOGGLE, ROW_CHOICE, ROW_SLIDER, ROW_COLOR, ROW_AUTOSTART, ROW_REPORT, ROW_RESET,
               ROW_QUIT } RowKind;

typedef struct {
    Page page;
    RowKind kind;
    TextId label;
    size_t offset;
    int count;
    TextId options[5];
    DWORD values[5];
    const wchar_t *unit;
} Row;

typedef struct {
    DWORD back, side, card, line, text, muted, accent, on_accent, control, hover;
} Theme;

#define AT(member) offsetof(Settings, member)

static const Row rows[] = {
    {PAGE_LOOK, ROW_CHOICE, TEXT_STYLE, AT(style), 5,
     {TEXT_STYLE_PERCENT, TEXT_STYLE_BATTERY, TEXT_STYLE_RING, TEXT_STYLE_TEXT, TEXT_STYLE_ICON},
     {0, 1, 2, 3, 4}, NULL},
    {PAGE_LOOK, ROW_SLIDER, TEXT_ICON_SIZE, AT(icon_size), 0, {0}, {0}, L"%"},
    {PAGE_LOOK, ROW_SLIDER, TEXT_TEXT_SIZE, AT(text_size), 0, {0}, {0}, L"%"},
    {PAGE_LOOK, ROW_CHOICE, TEXT_WEIGHT, AT(weight), 3,
     {TEXT_WEIGHT_NORMAL, TEXT_WEIGHT_SEMIBOLD, TEXT_WEIGHT_BOLD}, {0, 1, 2}, NULL},
    {PAGE_LOOK, ROW_SLIDER, TEXT_SPACING, AT(spacing), 0, {0}, {0}, L"px"},
    {PAGE_LOOK, ROW_SLIDER, TEXT_OFFSET, AT(offset), 0, {0}, {0}, L"px"},
    {PAGE_LOOK, ROW_CHOICE, TEXT_BACKGROUND, AT(background), 3,
     {TEXT_NONE, TEXT_BACKGROUND_SHARED, TEXT_BACKGROUND_SEPARATE}, {0, 1, 2}, NULL},
    {PAGE_LOOK, ROW_SLIDER, TEXT_BACKGROUND_OPACITY, AT(background_opacity), 0, {0}, {0}, L"%"},
    {PAGE_LOOK, ROW_SLIDER, TEXT_CORNER_RADIUS, AT(corner_radius), 0, {0}, {0}, L"px"},

    {PAGE_CONTENT, ROW_TOGGLE, TEXT_WIDGET, AT(show_widget), 0, {0}, {0}, NULL},
    {PAGE_CONTENT, ROW_TOGGLE, TEXT_SHOW_NAMES, AT(show_names), 0, {0}, {0}, NULL},
    {PAGE_CONTENT, ROW_CHOICE, TEXT_NAME_POSITION, AT(name_position), 2,
     {TEXT_NAME_BESIDE, TEXT_NAME_ABOVE}, {0, 1}, NULL},
    {PAGE_CONTENT, ROW_SLIDER, TEXT_NAME_LENGTH, AT(name_length), 0, {0}, {0}, L""},
    {PAGE_CONTENT, ROW_TOGGLE, TEXT_PERCENT_SIGN, AT(percent_sign), 0, {0}, {0}, NULL},
    {PAGE_CONTENT, ROW_CHOICE, TEXT_CHARGE_MARK, AT(charge_mark), 3,
     {TEXT_MARK_BOLT, TEXT_MARK_PLUS, TEXT_NONE}, {MARK_BOLT, MARK_PLUS, MARK_NONE}, NULL},
    {PAGE_CONTENT, ROW_TOGGLE, TEXT_SEPARATORS, AT(separators), 0, {0}, {0}, NULL},
    {PAGE_CONTENT, ROW_TOGGLE, TEXT_REFRESH_BUTTON, AT(refresh_button), 0, {0}, {0}, NULL},
    {PAGE_CONTENT, ROW_TOGGLE, TEXT_HIDE_ASLEEP, AT(hide_asleep), 0, {0}, {0}, NULL},
    {PAGE_CONTENT, ROW_SLIDER, TEXT_ASLEEP_OPACITY, AT(asleep_opacity), 0, {0}, {0}, L"%"},

    {PAGE_COLORS, ROW_CHOICE, TEXT_COLOR_MODE, AT(color_mode), 2,
     {TEXT_COLORS_SIMPLE, TEXT_COLORS_LEVEL}, {0, 1}, NULL},
    {PAGE_COLORS, ROW_CHOICE, TEXT_TINT, AT(tint), 3, {TEXT_TINT_ALL, TEXT_TINT_ICON, TEXT_TINT_VALUE},
     {0, 1, 2}, NULL},
    {PAGE_COLORS, ROW_COLOR, TEXT_COLOR_NORMAL, AT(color_text), 0, {0}, {0}, NULL},
    {PAGE_COLORS, ROW_COLOR, TEXT_COLOR_GOOD, AT(color_good), 0, {0}, {0}, NULL},
    {PAGE_COLORS, ROW_COLOR, TEXT_COLOR_MEDIUM, AT(color_medium), 0, {0}, {0}, NULL},
    {PAGE_COLORS, ROW_COLOR, TEXT_COLOR_LOW, AT(color_low), 0, {0}, {0}, NULL},
    {PAGE_COLORS, ROW_COLOR, TEXT_COLOR_CHARGING, AT(color_charging), 0, {0}, {0}, NULL},
    {PAGE_COLORS, ROW_COLOR, TEXT_COLOR_BACKGROUND, AT(color_background), 0, {0}, {0}, NULL},
    {PAGE_COLORS, ROW_SLIDER, TEXT_LOW_LEVEL, AT(low_percent), 0, {0}, {0}, L"%"},
    {PAGE_COLORS, ROW_SLIDER, TEXT_MEDIUM_LEVEL, AT(medium_percent), 0, {0}, {0}, L"%"},

    {PAGE_GENERAL, ROW_AUTOSTART, TEXT_AUTOSTART, 0, 0, {0}, {0}, NULL},
    {PAGE_GENERAL, ROW_CHOICE, TEXT_ALERT, AT(alert_percent), 4,
     {TEXT_OFF, TEXT_COUNT, TEXT_COUNT, TEXT_COUNT}, {0, 10, 20, 30}, L"%"},
    {PAGE_GENERAL, ROW_TOGGLE, TEXT_ALERT_FULL, AT(alert_full), 0, {0}, {0}, NULL},
    {PAGE_GENERAL, ROW_CHOICE, TEXT_INTERVAL, AT(interval_minutes), 4,
     {TEXT_COUNT, TEXT_COUNT, TEXT_COUNT, TEXT_COUNT}, {1, 5, 15, 30}, L"min"},
    {PAGE_GENERAL, ROW_TOGGLE, TEXT_RIGHT_CLICK_MENU, AT(right_click_menu), 0, {0}, {0}, NULL},
    {PAGE_GENERAL, ROW_CHOICE, TEXT_LANGUAGE, AT(language), 3,
     {TEXT_LANGUAGE_AUTOMATIC, TEXT_LANGUAGE_TURKISH, TEXT_LANGUAGE_ENGLISH}, {0, 1, 2}, NULL},
    {PAGE_GENERAL, ROW_REPORT, TEXT_REPORT, 0, 0, {0}, {0}, NULL},
    {PAGE_GENERAL, ROW_RESET, TEXT_DEFAULTS, 0, 0, {0}, {0}, NULL},
    {PAGE_GENERAL, ROW_QUIT, TEXT_QUIT, 0, 0, {0}, {0}, NULL},
};

static const TextId page_titles[] = {TEXT_DEVICES, TEXT_PAGE_LOOK, TEXT_PAGE_CONTENT, TEXT_COLORS,
                                     TEXT_PAGE_GENERAL};
static const wchar_t page_icons[] = {0xE772, 0xE771, 0xE8FD, 0xE790, 0xE713};
static const DeviceKind kinds[] = {KIND_MOUSE, KIND_KEYBOARD, KIND_HEADSET, KIND_GAMEPAD, KIND_OTHER};

static const Theme dark_theme = {0x17191B, 0x1D2022, 0x232628, 0x33373A, 0xF1F3F4, 0x9AA2A8, 0x45C772,
                                 0x07160C, 0x33383B, 0x3E4448};
static const Theme light_theme = {0xF4F6F6, 0xE9ECED, 0xFFFFFF, 0xDFE4E6, 0x15191B, 0x5B666C, 0x1A7F3C,
                                  0xFFFFFF, 0xE7EBED, 0xDAE0E3};

static HWND window;
static Settings settings;
static DeviceList devices;
static Theme theme;
static BOOL light;
static Page page;
static UINT dpi = 96;
static HFONT body_font, strong_font, title_font, small_font, icon_font, large_icon_font;
static HBRUSH card_brush, control_brush;
static WNDPROC button_proc, list_proc;
static HWND hovered;
static BOOL loading, received;

void launch_customize(void)
{
    wchar_t path[MAX_PATH], command[MAX_PATH + 16];
    STARTUPINFOW startup = {.cb = sizeof startup};
    PROCESS_INFORMATION process;
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);

    if (!length || length >= MAX_PATH)
        return;
    wsprintfW(command, L"\"%s\" --settings", path);
    if (CreateProcessW(path, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) {
        AllowSetForegroundWindow(process.dwProcessId);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
}

void send_devices(HWND customize_window, const DeviceList *list)
{
    COPYDATASTRUCT data = {DEVICES_MESSAGE, sizeof *list, (void *)list};
    DWORD_PTR result;

    SendMessageTimeoutW(customize_window, WM_COPYDATA, 0, (LPARAM)&data, SMTO_ABORTIFHUNG, 500,
                        &result);
}

static int px(int value)
{
    return MulDiv(value, (int)dpi, 96);
}

static RECT area_of(int left, int top, int width, int height)
{
    RECT area = {px(left), px(top), px(left + width), px(top + height)};
    return area;
}

static BOOL is_pinned(void)
{
    return settings.pinned[0] != L'\0';
}

static void tell_main(UINT message)
{
    HWND main_window = FindWindowW(MAIN_WINDOW_CLASS, NULL);

    if (main_window)
        PostMessageW(main_window, message, 0, 0);
}

static void notify_main(void)
{
    tell_main(WM_CUSTOMIZE_CHANGED);
}

static void refresh_preview(void)
{
    RECT area = area_of(CONTENT_LEFT, PREVIEW_TOP, CONTENT_WIDTH, PREVIEW_HEIGHT);

    InvalidateRect(window, &area, FALSE);
}

static void apply(void)
{
    save_settings(&settings);
    notify_main();
    refresh_preview();
}

static void store_devices(void)
{
    for (int i = 0; i < devices.count; i++)
        save_device_preferences(&devices.items[i], (DWORD)i);
    notify_main();
    refresh_preview();
}

static DWORD *setting(const Row *row)
{
    return (DWORD *)((BYTE *)&settings + row->offset);
}

static BOOL row_enabled(const Row *row)
{
    const DWORD *value = setting(row);

    if (row->kind == ROW_AUTOSTART || row->kind >= ROW_REPORT)
        return TRUE;
    if (value == &settings.background_opacity || value == &settings.corner_radius ||
        value == &settings.color_background)
        return settings.background != BACKGROUND_NONE;
    if (value == &settings.name_position || value == &settings.name_length)
        return settings.show_names;
    if (value == &settings.percent_sign)
        return settings.style == STYLE_PERCENT || settings.style == STYLE_TEXT ||
               (settings.style == STYLE_RING && settings.show_names && settings.name_position == NAME_ABOVE);
    if (value == &settings.color_good || value == &settings.color_medium ||
        value == &settings.medium_percent)
        return settings.color_mode == COLORS_BY_LEVEL;
    if (value == &settings.asleep_opacity)
        return !settings.hide_asleep;
    if (value == &settings.icon_size)
        return settings.style != STYLE_TEXT;
    return TRUE;
}

static int row_top(int position)
{
    return CARD_TOP + position * ROW_HEIGHT;
}

static void option_text(const Row *row, int option, wchar_t out[48])
{
    if (row->options[option] != TEXT_COUNT)
        lstrcpynW(out, text(row->options[option]), 48);
    else if (row->unit[0] == L'%')
        format_percent((int)row->values[option], out);
    else
        wsprintfW(out, text(TEXT_MINUTES), row->values[option]);
}

static void create_fonts(void)
{
    HFONT *fonts[] = {&body_font, &strong_font, &title_font, &small_font, &icon_font, &large_icon_font};

    for (int i = 0; i < (int)ARRAYSIZE(fonts); i++)
        if (*fonts[i])
            DeleteObject(*fonts[i]);
    body_font = make_font(px(13), FW_NORMAL, L"Segoe UI");
    strong_font = make_font(px(13), FW_SEMIBOLD, L"Segoe UI");
    title_font = make_font(px(20), FW_SEMIBOLD, L"Segoe UI");
    small_font = make_font(px(12), FW_NORMAL, L"Segoe UI");
    icon_font = make_font(px(16), FW_NORMAL, L"Segoe MDL2 Assets");
    large_icon_font = make_font(px(20), FW_NORMAL, L"Segoe MDL2 Assets");
}

static COLORREF to_colorref(DWORD color)
{
    return RGB(color >> 16 & 0xFF, color >> 8 & 0xFF, color & 0xFF);
}

static void load_theme(void)
{
    HMODULE library = LoadLibraryExW(L"dwmapi.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetWindowAttribute set_attribute =
        library ? (SetWindowAttribute)(void *)GetProcAddress(library, "DwmSetWindowAttribute") : NULL;
    BOOL dark;

    light = apps_are_light();
    theme = light ? light_theme : dark_theme;
    if (card_brush)
        DeleteObject(card_brush);
    if (control_brush)
        DeleteObject(control_brush);
    card_brush = CreateSolidBrush(to_colorref(theme.card));
    control_brush = CreateSolidBrush(to_colorref(theme.control));
    dark = !light;
    if (set_attribute)
        set_attribute(window, 20, &dark, sizeof dark);
}

static void apply_native_theme(HWND control)
{
    HMODULE library = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetTheme set_theme = library ? (SetTheme)(void *)GetProcAddress(library, "SetWindowTheme") : NULL;

    if (set_theme)
        set_theme(control, light ? L"Explorer" : L"DarkMode_Explorer", NULL);
}

static LRESULT CALLBACK hover_proc(HWND control, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_MOUSEMOVE && hovered != control) {
        TRACKMOUSEEVENT track = {sizeof track, TME_LEAVE, control, 0};
        HWND previous = hovered;
        hovered = control;
        TrackMouseEvent(&track);
        if (previous)
            InvalidateRect(previous, NULL, FALSE);
        InvalidateRect(control, NULL, FALSE);
    } else if (message == WM_MOUSELEAVE && hovered == control) {
        hovered = NULL;
        InvalidateRect(control, NULL, FALSE);
    } else if (message == WM_SETCURSOR) {
        SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_HAND));
        return TRUE;
    } else if (message == WM_ERASEBKGND) {
        return 1;
    }
    return CallWindowProcW(button_proc, control, message, wparam, lparam);
}

static HWND add_button(int id, const wchar_t *label, RECT area, DWORD style, BOOL enabled)
{
    HWND button = CreateWindowExW(0, L"BUTTON", label, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | style |
                                      (enabled ? 0 : WS_DISABLED),
                                  area.left, area.top, area.right - area.left, area.bottom - area.top,
                                  window, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);

    button_proc = (WNDPROC)SetWindowLongPtrW(button, GWLP_WNDPROC, (LONG_PTR)hover_proc);
    return button;
}

static int chip_width(HDC dc, const wchar_t *label)
{
    return text_size(dc, body_font, label).cx + px(24);
}

static void add_choices(HDC dc, const Row *row, int id, int top, BOOL enabled)
{
    int right = px(CONTENT_LEFT + CONTENT_WIDTH - CARD_PADDING);

    for (int option = row->count - 1; option >= 0; option--) {
        wchar_t label[48];
        RECT area;
        BOOL chosen = *setting(row) == row->values[option];

        option_text(row, option, label);
        area.right = right;
        area.left = right - chip_width(dc, label);
        area.top = px(top + 7);
        area.bottom = px(top + ROW_HEIGHT - 7);
        add_button(id + option, label, area, (option ? 0 : WS_GROUP) | (chosen ? WS_TABSTOP : 0), enabled);
        right = area.left - px(6);
    }
}

static void add_slider(const Row *row, int id, int top, BOOL enabled)
{
    RECT area = area_of(CONTENT_LEFT + CONTENT_WIDTH - 296, top + 9, 220, ROW_HEIGHT - 18);
    DWORD low = 0, high = 100;
    HWND slider;

    setting_range(&settings, setting(row), &low, &high);
    slider = CreateWindowExW(0, TRACKBAR_CLASSW, text(row->label),
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_GROUP | TBS_NOTICKS | TBS_BOTH |
                                 (enabled ? 0 : WS_DISABLED),
                             area.left, area.top, area.right - area.left, area.bottom - area.top, window,
                             (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(slider, TBM_SETRANGEMIN, FALSE, (LPARAM)low);
    SendMessageW(slider, TBM_SETRANGEMAX, FALSE, (LPARAM)high);
    SendMessageW(slider, TBM_SETPAGESIZE, 0, max(1, (LPARAM)(high - low) / 10));
    SendMessageW(slider, TBM_SETPOS, TRUE, (LPARAM)*setting(row));
}

static void add_row(HDC dc, const Row *row, int index, int position)
{
    int id = ID_ROW + index * ROW_STRIDE, top = row_top(position);
    int right = CONTENT_LEFT + CONTENT_WIDTH - CARD_PADDING;
    BOOL enabled = row_enabled(row);

    switch (row->kind) {
    case ROW_TOGGLE:
    case ROW_AUTOSTART:
        add_button(id, text(row->label), area_of(right - 42, top + 10, 42, 23), WS_TABSTOP | WS_GROUP,
                   enabled);
        break;
    case ROW_CHOICE:
        add_choices(dc, row, id, top, enabled);
        break;
    case ROW_SLIDER:
        add_slider(row, id, top, enabled);
        break;
    case ROW_COLOR:
        add_button(id, text(row->label), area_of(right - 48, top + 8, 48, 27), WS_TABSTOP | WS_GROUP,
                   enabled);
        if (*setting(row) != COLOR_AUTOMATIC)
            add_button(id + 1, text(TEXT_AUTOMATIC_COLOR),
                       area_of(right - 48 - 8 - 90, top + 8, 90, 27), WS_TABSTOP, enabled);
        break;
    case ROW_REPORT:
    case ROW_RESET:
    case ROW_QUIT:
        add_button(id, text(row->kind == ROW_REPORT  ? TEXT_CREATE
                            : row->kind == ROW_RESET ? TEXT_RESET : TEXT_QUIT_SHORT),
                   area_of(right - 110, top + 7, 110, 29), WS_TABSTOP | WS_GROUP, TRUE);
        break;
    }
}

static int selected_device(void)
{
    int selected = (int)SendDlgItemMessageW(window, ID_LIST, LB_GETCURSEL, 0, 0);

    return selected >= 0 && selected < devices.count ? selected : -1;
}

static void show_selected_device(void)
{
    int selected = selected_device();
    HWND name = GetDlgItem(window, ID_NAME);

    if (page != PAGE_DEVICES)
        return;
    if (GetFocus() != name || selected < 0) {
        loading = TRUE;
        SetWindowTextW(name, selected < 0 ? L"" : devices.items[selected].name);
        loading = FALSE;
    }
    EnableWindow(name, selected >= 0);
    EnableWindow(GetDlgItem(window, ID_UP), selected > 0);
    EnableWindow(GetDlgItem(window, ID_DOWN), selected >= 0 && selected < devices.count - 1);
    for (int i = 0; i < (int)ARRAYSIZE(kinds); i++) {
        HWND button = GetDlgItem(window, ID_KIND + i);
        EnableWindow(button, selected >= 0);
        InvalidateRect(button, NULL, FALSE);
    }
    for (int id = ID_TRAY_LOWEST; id <= ID_TRAY_THIS; id++) {
        HWND button = GetDlgItem(window, id);
        EnableWindow(button, selected >= 0);
        InvalidateRect(button, NULL, FALSE);
    }
    ShowWindow(GetDlgItem(window, ID_LIST), devices.count ? SW_SHOWNA : SW_HIDE);
}

static void fill_devices(int selected)
{
    HWND list = GetDlgItem(window, ID_LIST);

    if (!list)
        return;
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < devices.count; i++)
        SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)devices.items[i].name);
    if (devices.count)
        SendMessageW(list, LB_SETCURSEL, (WPARAM)max(0, min(selected, devices.count - 1)), 0);
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(list, NULL, TRUE);
    show_selected_device();
}

static void toggle_device(int index)
{
    devices.items[index].hidden = !devices.items[index].hidden;
    InvalidateRect(GetDlgItem(window, ID_LIST), NULL, FALSE);
    store_devices();
}

static LRESULT CALLBACK device_list_proc(HWND list, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_KEYDOWN && wparam == VK_SPACE && selected_device() >= 0) {
        toggle_device(selected_device());
        return 0;
    }
    if (message == WM_LBUTTONDOWN || message == WM_LBUTTONDBLCLK) {
        LRESULT hit = SendMessageW(list, LB_ITEMFROMPOINT, 0, lparam);
        RECT client;
        GetClientRect(list, &client);
        if (!HIWORD(hit) && LOWORD(hit) < devices.count && GET_X_LPARAM(lparam) > client.right - px(64)) {
            toggle_device(LOWORD(hit));
            return 0;
        }
    }
    return CallWindowProcW(list_proc, list, message, wparam, lparam);
}

static void add_device_controls(void)
{
    HINSTANCE instance = GetModuleHandleW(NULL);
    RECT area = area_of(CONTENT_LEFT + 6, CARD_TOP + 6, CONTENT_WIDTH - 12, DEVICE_LIST_HEIGHT);
    int top = CARD_TOP + DEVICE_LIST_HEIGHT + 22;
    int right = CONTENT_LEFT + CONTENT_WIDTH - CARD_PADDING;
    static const TextId kind_names[] = {TEXT_MOUSE, TEXT_KEYBOARD, TEXT_HEADSET, TEXT_GAMEPAD, TEXT_OTHER};
    HWND control = CreateWindowExW(0, L"LISTBOX", text(TEXT_DEVICES),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_GROUP | WS_VSCROLL |
                                       LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOTIFY |
                                       LBS_NOINTEGRALHEIGHT,
                                   area.left, area.top, area.right - area.left, area.bottom - area.top,
                                   window, (HMENU)ID_LIST, instance, NULL);

    SendMessageW(control, LB_SETITEMHEIGHT, 0, px(DEVICE_ROW_HEIGHT));
    list_proc = (WNDPROC)SetWindowLongPtrW(control, GWLP_WNDPROC, (LONG_PTR)device_list_proc);
    apply_native_theme(control);

    area = area_of(right - 250 + 10, top + 13, 230, 18);
    control = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_GROUP | ES_AUTOHSCROLL,
                              area.left, area.top, area.right - area.left, area.bottom - area.top, window,
                              (HMENU)ID_NAME, instance, NULL);
    SendMessageW(control, WM_SETFONT, (WPARAM)body_font, FALSE);
    SendMessageW(control, EM_SETLIMITTEXT, NAME_CHARS - 1, 0);

    for (int i = 0; i < (int)ARRAYSIZE(kinds); i++)
        add_button(ID_KIND + i, text(kind_names[i]),
                   area_of(right - 250 + i * 51, top + ROW_HEIGHT + 7, 46, 29),
                   WS_TABSTOP | (i ? 0 : WS_GROUP), TRUE);
    add_button(ID_UP, text(TEXT_MOVE_UP), area_of(right - 250, top + 2 * ROW_HEIGHT + 7, 121, 29),
               WS_TABSTOP | WS_GROUP, TRUE);
    add_button(ID_DOWN, text(TEXT_MOVE_DOWN), area_of(right - 121, top + 2 * ROW_HEIGHT + 7, 121, 29),
               WS_TABSTOP, TRUE);
    add_button(ID_TRAY_LOWEST, text(TEXT_TRAY_LOWEST),
               area_of(right - 250, top + 3 * ROW_HEIGHT + 7, 121, 29), WS_TABSTOP | WS_GROUP, TRUE);
    add_button(ID_TRAY_THIS, text(TEXT_TRAY_THIS),
               area_of(right - 121, top + 3 * ROW_HEIGHT + 7, 121, 29), WS_TABSTOP, TRUE);
    add_button(ID_REFRESH, text(TEXT_REFRESH_SHORT),
               area_of(CONTENT_LEFT + CONTENT_WIDTH - 100, TITLE_TOP, 100, 29), WS_TABSTOP | WS_GROUP, TRUE);
    fill_devices(0);
}

static BOOL CALLBACK destroy_child(HWND child, LPARAM parent)
{
    if (GetParent(child) == (HWND)parent)
        DestroyWindow(child);
    return TRUE;
}

static void build_page(void)
{
    HWND focus = GetFocus();
    int focused = focus && GetParent(focus) == window ? GetDlgCtrlID(focus) : ID_PAGE + (int)page;
    HDC dc = CreateCompatibleDC(NULL);
    int position = 0;

    loading = TRUE;
    hovered = NULL;
    SendMessageW(window, WM_SETREDRAW, FALSE, 0);
    EnumChildWindows(window, destroy_child, (LPARAM)window);
    for (int i = 0; i < PAGE_COUNT; i++)
        add_button(ID_PAGE + i, text(page_titles[i]), area_of(10, 84 + i * 42, SIDEBAR_WIDTH - 20, 38),
                   (i ? 0 : WS_GROUP) | (i == (int)page ? WS_TABSTOP : 0), TRUE);
    if (page == PAGE_DEVICES)
        add_device_controls();
    for (int i = 0; i < (int)ARRAYSIZE(rows); i++)
        if (rows[i].page == page)
            add_row(dc, &rows[i], i, position++);
    loading = FALSE;
    DeleteDC(dc);
    SetFocus(GetDlgItem(window, focused));
    SendMessageW(window, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

static void sample_devices(DeviceList *list)
{
    static const struct { TextId name; DeviceKind kind; int battery; BOOL connected, charging; } samples[] = {
        {TEXT_MOUSE, KIND_MOUSE, 85, TRUE, FALSE},
        {TEXT_KEYBOARD, KIND_KEYBOARD, 45, TRUE, FALSE},
        {TEXT_HEADSET, KIND_HEADSET, 15, TRUE, FALSE},
        {TEXT_GAMEPAD, KIND_GAMEPAD, 70, TRUE, TRUE},
    };

    list->count = 0;
    for (int i = 0; i < (int)ARRAYSIZE(samples); i++) {
        Device *device = &list->items[list->count++];
        ZeroMemory(device, sizeof *device);
        lstrcpynW(device->name, text(samples[i].name), NAME_CHARS);
        device->kind = samples[i].kind;
        device->battery = samples[i].battery;
        device->connected = samples[i].connected;
        device->charging = samples[i].charging;
        device->has_receiver = TRUE;
    }
}

static void paint_preview(Canvas *canvas)
{
    static DeviceList samples;
    RECT area = area_of(CONTENT_LEFT, PREVIEW_TOP, CONTENT_WIDTH, PREVIEW_HEIGHT);
    RECT strip = area, clock = area;
    BOOL light_bar = taskbar_is_light();
    DWORD ink = light_bar ? 0x1A1D1F : 0xF3F5F6;
    SIZE taskbar = {px(CONTENT_WIDTH), px(40)};
    Canvas bar;

    paint_box(canvas, box_of(&area), (float)px(12), light ? 0xCFE3D6 : 0x1F3A2A, 255);
    strip.top = strip.bottom - taskbar.cy;
    if (!canvas_create(&bar, area.right - area.left, area.bottom - area.top))
        return;
    canvas_clear(&bar, 0, 0);
    paint_box(&bar, (Box){0, (float)(area.bottom - area.top - taskbar.cy), (float)taskbar.cx,
                          (float)taskbar.cy},
              0, light_bar ? 0xEEF1F2 : 0x101416, 255);
    SetRect(&clock, taskbar.cx - px(150), area.bottom - area.top - taskbar.cy, taskbar.cx - px(66),
            area.bottom - area.top);
    paint_text(&bar, icon_font, L"\xE70E  \xE839  \xE767", clock, DT_RIGHT | DT_VCENTER | DT_SINGLELINE, ink,
               230);
    clock.left = taskbar.cx - px(58);
    clock.right = taskbar.cx - px(12);
    paint_text(&bar, small_font, L"12:30", clock, DT_CENTER | DT_VCENTER | DT_SINGLELINE, ink, 255);
    if (settings.show_widget) {
        const DeviceList *list = &devices;
        Settings shown = settings;
        POINT origin;
        SIZE size;
        if (!devices.count && !FindWindowW(MAIN_WINDOW_CLASS, NULL)) {
            sample_devices(&samples);
            list = &samples;
        }
        shown.offset = min(settings.offset, 200);
        size = bar_measure(list, &shown, taskbar, dpi);
        origin.x = taskbar.cx - px(154) - size.cx - px((int)shown.offset);
        origin.y = area.bottom - area.top - taskbar.cy;
        bar_draw(&bar, origin, list, &shown, taskbar, dpi, REFRESH_IDLE);
    }
    for (int y = 0; y < bar.height; y++) {
        for (int x = 0; x < bar.width; x++) {
            DWORD *target = &canvas->pixels[(area.top + y) * canvas->width + area.left + x];
            float radius = (float)px(12), dx = 0, dy = (float)(y + 1) - ((float)bar.height - radius);
            if (!(bar.pixels[y * bar.width + x] >> 24))
                continue;
            if ((float)x < radius)
                dx = radius - (float)x;
            else if ((float)x > (float)bar.width - radius)
                dx = (float)x - ((float)bar.width - radius);
            if (dy > 0 && dx > 0 && dx * dx + dy * dy > radius * radius)
                continue;
            *target = bar.pixels[y * bar.width + x];
        }
    }
    canvas_destroy(&bar);
    SetRect(&clock, area.left + px(16), area.top + px(8), area.right, area.top + px(44));
    paint_text(canvas, strong_font, text(TEXT_PREVIEW), clock, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
               light ? 0x1D3A29 : 0xBFE5CC, 255);
}

static void paint_label(Canvas *canvas, const wchar_t *label, int top, BOOL enabled)
{
    RECT area = area_of(CONTENT_LEFT + CARD_PADDING, top, CONTENT_WIDTH - 2 * CARD_PADDING, ROW_HEIGHT);

    paint_text(canvas, body_font, label, area, DT_LEFT | DT_VCENTER | DT_SINGLELINE, theme.text,
               enabled ? 255 : 100);
}

static void paint_line(Canvas *canvas, int top)
{
    RECT area = area_of(CONTENT_LEFT + CARD_PADDING, top, CONTENT_WIDTH - 2 * CARD_PADDING, 1);

    area.bottom = area.top + 1;
    paint_box(canvas, box_of(&area), 0, theme.line, 255);
}

static void paint_rows(Canvas *canvas)
{
    int count = 0, position = 0;
    RECT card;

    for (int i = 0; i < (int)ARRAYSIZE(rows); i++)
        count += rows[i].page == page;
    card = area_of(CONTENT_LEFT, CARD_TOP, CONTENT_WIDTH, count * ROW_HEIGHT);
    paint_box(canvas, box_of(&card), (float)px(10), theme.card, 255);
    for (int i = 0; i < (int)ARRAYSIZE(rows); i++) {
        const Row *row = &rows[i];
        int top = row_top(position);
        BOOL enabled = row_enabled(row);
        if (row->page != page)
            continue;
        if (position++)
            paint_line(canvas, top);
        paint_label(canvas, text(row->label), top, enabled);
        if (row->kind == ROW_SLIDER) {
            RECT area = area_of(CONTENT_LEFT + CONTENT_WIDTH - CARD_PADDING - 56, top, 56, ROW_HEIGHT);
            wchar_t value[24];
            if (row->unit[0] == L'%')
                format_percent((int)*setting(row), value);
            else
                wsprintfW(value, row->unit[0] ? L"%u %s" : L"%u", *setting(row), row->unit);
            paint_text(canvas, body_font, value, area, DT_RIGHT | DT_VCENTER | DT_SINGLELINE, theme.muted,
                       enabled ? 255 : 100);
        }
    }
}

static void paint_devices(Canvas *canvas)
{
    int top = CARD_TOP + DEVICE_LIST_HEIGHT + 22, right = CONTENT_LEFT + CONTENT_WIDTH - CARD_PADDING;
    RECT list = area_of(CONTENT_LEFT, CARD_TOP, CONTENT_WIDTH, DEVICE_LIST_HEIGHT + 12);
    RECT card = area_of(CONTENT_LEFT, top, CONTENT_WIDTH, 4 * ROW_HEIGHT);
    RECT edit = area_of(right - 250, top + 7, 250, 29);
    BOOL enabled = selected_device() >= 0;

    paint_box(canvas, box_of(&list), (float)px(10), theme.card, 255);
    paint_box(canvas, box_of(&card), (float)px(10), theme.card, 255);
    paint_label(canvas, text(TEXT_DEVICE_NAME), top, enabled);
    paint_line(canvas, top + ROW_HEIGHT);
    paint_label(canvas, text(TEXT_DEVICE_KIND), top + ROW_HEIGHT, enabled);
    paint_line(canvas, top + 2 * ROW_HEIGHT);
    paint_label(canvas, text(TEXT_DEVICE_ORDER), top + 2 * ROW_HEIGHT, enabled);
    paint_line(canvas, top + 3 * ROW_HEIGHT);
    paint_label(canvas, text(TEXT_TRAY_ICON), top + 3 * ROW_HEIGHT, enabled);
    if (!devices.count)
        paint_text(canvas, body_font, text(received ? TEXT_NO_DEVICES : TEXT_SCANNING), list,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE, theme.muted, 255);
    paint_box(canvas, box_of(&edit), (float)px(6), theme.control, 255);
}

static void paint_window(void)
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    RECT client, area;
    Canvas canvas;

    GetClientRect(window, &client);
    if (canvas_create(&canvas, client.right, client.bottom)) {
        canvas_clear(&canvas, theme.back, 255);
        SetRect(&area, 0, 0, px(SIDEBAR_WIDTH), client.bottom);
        paint_box(&canvas, box_of(&area), 0, theme.side, 255);
        area = area_of(20, 24, 32, 32);
        paint_box(&canvas, box_of(&area), (float)px(8), theme.accent, 255);
        paint_text(&canvas, large_icon_font, L"\xE83F", area, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                   theme.on_accent, 255);
        area = area_of(62, 24, 110, 32);
        paint_text(&canvas, title_font, L"Pulsium", area, DT_LEFT | DT_VCENTER | DT_SINGLELINE, theme.text,
                   255);
        area = area_of(20, WINDOW_HEIGHT - 118, SIDEBAR_WIDTH - 36, 76);
        paint_text(&canvas, small_font, text(TEXT_BACKGROUND_HINT), area, DT_LEFT | DT_WORDBREAK, theme.muted,
                   255);
        area = area_of(20, WINDOW_HEIGHT - 36, SIDEBAR_WIDTH - 40, 20);
        paint_text(&canvas, small_font, L"v" PULSIUM_VERSION, area, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                   theme.muted, 255);
        paint_preview(&canvas);
        area = area_of(CONTENT_LEFT, TITLE_TOP, CONTENT_WIDTH, 30);
        paint_text(&canvas, title_font, text(page_titles[page]), area, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                   theme.text, 255);
        if (page == PAGE_DEVICES)
            paint_devices(&canvas);
        else
            paint_rows(&canvas);
        GdiFlush();
        BitBlt(dc, paint.rcPaint.left, paint.rcPaint.top, paint.rcPaint.right - paint.rcPaint.left,
               paint.rcPaint.bottom - paint.rcPaint.top, canvas.dc, paint.rcPaint.left, paint.rcPaint.top,
               SRCCOPY);
        canvas_destroy(&canvas);
    }
    EndPaint(window, &paint);
}

static void paint_toggle(Canvas *canvas, Box box, BOOL on, int alpha)
{
    float inset = (float)px(3), size = box.height - 2 * inset;
    Box knob = {on ? box.x + box.width - size - inset : box.x + inset, box.y + inset, size, size};

    paint_box(canvas, box, box.height / 2, on ? theme.accent : theme.control, alpha);
    if (!on)
        paint_frame(canvas, box, box.height / 2, 1, theme.muted, alpha / 2);
    paint_box(canvas, knob, size / 2, on ? theme.on_accent : theme.muted, alpha);
}

static void paint_page_button(Canvas *canvas, const DRAWITEMSTRUCT *item, const wchar_t *label, BOOL hot)
{
    RECT area = {0, 0, canvas->width, canvas->height}, icon = area;
    wchar_t glyph[2] = {page_icons[item->CtlID - ID_PAGE]};
    BOOL current = item->CtlID - ID_PAGE == (UINT)page;

    canvas_clear(canvas, theme.side, 255);
    if (current || hot)
        paint_box(canvas, box_of(&area), (float)px(8), current ? theme.card : theme.hover,
                  current ? 255 : 110);
    icon.left = px(12);
    area.left = px(42);
    paint_text(canvas, icon_font, glyph, icon, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
               current ? theme.accent : theme.muted, 255);
    paint_text(canvas, current ? strong_font : body_font, label, area, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
               theme.text, 255);
}

static void paint_chip(Canvas *canvas, HFONT font, const wchar_t *label, BOOL chosen, BOOL hot, int alpha)
{
    RECT area = {0, 0, canvas->width, canvas->height};

    paint_box(canvas, box_of(&area), (float)px(6),
              chosen ? theme.accent : hot ? theme.hover : theme.control, alpha);
    paint_text(canvas, font, label, area, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
               chosen ? theme.on_accent : theme.text, alpha);
}

static void draw_button(const DRAWITEMSTRUCT *item)
{
    int id = (int)item->CtlID, index = (id - ID_ROW) / ROW_STRIDE, option = (id - ID_ROW) % ROW_STRIDE;
    BOOL hot = hovered == item->hwndItem && !(item->itemState & ODS_DISABLED);
    int alpha = item->itemState & ODS_DISABLED ? 90 : 255;
    wchar_t label[64];
    Canvas canvas;
    RECT area;

    GetWindowTextW(item->hwndItem, label, ARRAYSIZE(label));
    if (!canvas_create(&canvas, item->rcItem.right, item->rcItem.bottom))
        return;
    canvas_clear(&canvas, id == ID_REFRESH ? theme.back : theme.card, 255);
    SetRect(&area, 0, 0, canvas.width, canvas.height);

    if (id < ID_LIST) {
        paint_page_button(&canvas, item, label, hot);
    } else if (id >= ID_KIND && id < ID_ROW) {
        wchar_t glyph[2] = {kind_glyph(kinds[id - ID_KIND])};
        int selected = selected_device();
        paint_chip(&canvas, icon_font, glyph,
                   selected >= 0 && devices.items[selected].kind == kinds[id - ID_KIND], hot, alpha);
    } else if (id == ID_TRAY_LOWEST || id == ID_TRAY_THIS) {
        int selected = selected_device();
        BOOL pinned = selected >= 0 && !lstrcmpW(settings.pinned, devices.items[selected].id);
        paint_chip(&canvas, body_font, label, id == ID_TRAY_THIS ? pinned : !is_pinned(), hot, alpha);
    } else if (id < ID_ROW) {
        paint_chip(&canvas, body_font, label, FALSE, hot, alpha);
    } else if (rows[index].kind == ROW_TOGGLE || rows[index].kind == ROW_AUTOSTART) {
        BOOL on = rows[index].kind == ROW_TOGGLE ? *setting(&rows[index]) != 0 : autostart_enabled();
        paint_toggle(&canvas, box_of(&area), on, alpha);
    } else if (rows[index].kind == ROW_COLOR && !option) {
        paint_box(&canvas, box_of(&area), (float)px(6), resolve_color(&settings, setting(&rows[index])),
                  alpha);
        paint_frame(&canvas, box_of(&area), (float)px(6), hot ? 2 : 1, hot ? theme.accent : theme.muted,
                    alpha);
    } else {
        BOOL chosen = rows[index].kind == ROW_CHOICE &&
                      *setting(&rows[index]) == rows[index].values[option];
        paint_chip(&canvas, body_font, label, chosen, hot, alpha);
    }
    if (item->itemState & ODS_FOCUS && !(item->itemState & ODS_NOFOCUSRECT))
        paint_frame(&canvas, box_of(&area), (float)px(7), (float)max(2, px(2)), theme.text, 200);
    GdiFlush();
    BitBlt(item->hDC, 0, 0, canvas.width, canvas.height, canvas.dc, 0, 0, SRCCOPY);
    canvas_destroy(&canvas);
}

static void draw_device(const DRAWITEMSTRUCT *item)
{
    const UINT format = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
    int width = item->rcItem.right - item->rcItem.left, height = item->rcItem.bottom - item->rcItem.top;
    RECT area = {0, 0, width, height}, line;
    wchar_t glyph[2] = {0}, status[STATUS_CHARS];
    const Device *device;
    Canvas canvas;
    int alpha;

    if ((int)item->itemID < 0 || (int)item->itemID >= devices.count || !canvas_create(&canvas, width, height))
        return;
    device = &devices.items[item->itemID];
    alpha = device->hidden ? 120 : 255;
    canvas_clear(&canvas, theme.card, 255);
    if (item->itemState & ODS_SELECTED) {
        InflateRect(&area, -px(2), -px(2));
        paint_box(&canvas, box_of(&area), (float)px(8), theme.control, 255);
        if (item->itemState & ODS_FOCUS && !(item->itemState & ODS_NOFOCUSRECT))
            paint_frame(&canvas, box_of(&area), (float)px(8), 2, theme.accent, 255);
    }
    glyph[0] = kind_glyph(device->kind);
    SetRect(&line, px(14), 0, px(44), height);
    paint_text(&canvas, large_icon_font, glyph, line, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
               device->connected ? theme.accent : theme.muted, alpha);
    SetRect(&line, px(50), px(5), width - px(70), px(24));
    paint_text(&canvas, strong_font, device->name, line, format, theme.text, alpha);
    format_status(device, status);
    SetRect(&line, px(50), px(23), width - px(70), px(41));
    paint_text(&canvas, small_font, status, line, format, theme.muted, alpha);
    SetRect(&line, width - px(56), (height - px(23)) / 2, width - px(14), (height + px(23)) / 2);
    paint_toggle(&canvas, box_of(&line), !device->hidden, 255);
    GdiFlush();
    BitBlt(item->hDC, item->rcItem.left, item->rcItem.top, width, height, canvas.dc, 0, 0, SRCCOPY);
    canvas_destroy(&canvas);
}

static LRESULT draw_slider(const NMCUSTOMDRAW *draw)
{
    HWND slider = draw->hdr.hwndFrom;
    BOOL enabled = IsWindowEnabled(slider);
    int low = (int)SendMessageW(slider, TBM_GETRANGEMIN, 0, 0);
    int high = (int)SendMessageW(slider, TBM_GETRANGEMAX, 0, 0);
    int value = (int)SendMessageW(slider, TBM_GETPOS, 0, 0), alpha = enabled ? 255 : 90;
    float radius = (float)px(8), start, length, middle, knob;
    RECT client, thumb;
    Canvas canvas;

    if (draw->dwDrawStage != CDDS_PREPAINT)
        return CDRF_DODEFAULT;
    GetClientRect(slider, &client);
    SendMessageW(slider, TBM_GETTHUMBRECT, 0, (LPARAM)&thumb);
    if (!canvas_create(&canvas, client.right, client.bottom))
        return CDRF_DODEFAULT;
    canvas_clear(&canvas, theme.card, 255);
    start = radius + 2;
    length = (float)client.right - 2 * start;
    middle = (float)client.bottom / 2;
    knob = start + length * (float)(value - low) / (float)max(1, high - low);
    paint_box(&canvas, (Box){start, middle - (float)px(2), length, (float)px(4)}, (float)px(2),
              theme.control, 255);
    paint_box(&canvas, (Box){start, middle - (float)px(2), knob - start, (float)px(4)}, (float)px(2),
              theme.accent, alpha);
    if (GetFocus() == slider)
        paint_box(&canvas, (Box){knob - radius - 2, middle - radius - 2, 2 * radius + 4, 2 * radius + 4},
                  radius + 2, theme.accent, 90);
    paint_box(&canvas, (Box){knob - radius, middle - radius, 2 * radius, 2 * radius}, radius,
              enabled ? theme.accent : theme.muted, alpha);
    paint_box(&canvas, (Box){knob - radius / 2.4f, middle - radius / 2.4f, radius / 1.2f, radius / 1.2f},
              radius, theme.card, 255);
    GdiFlush();
    BitBlt(draw->hdc, 0, 0, client.right, client.bottom, canvas.dc, 0, 0, SRCCOPY);
    canvas_destroy(&canvas);
    return CDRF_SKIPDEFAULT;
}

static void choose_color(DWORD *color)
{
    static COLORREF palette[16];
    HMODULE library = LoadLibraryExW(L"comdlg32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    PickColor pick = library ? (PickColor)(void *)GetProcAddress(library, "ChooseColorW") : NULL;
    CHOOSECOLORW request = {
        .lStructSize = sizeof request,
        .hwndOwner = window,
        .rgbResult = to_colorref(resolve_color(&settings, color)),
        .lpCustColors = palette,
        .Flags = CC_FULLOPEN | CC_RGBINIT,
    };

    if (pick && pick(&request)) {
        *color = (DWORD)GetRValue(request.rgbResult) << 16 | (DWORD)GetGValue(request.rgbResult) << 8 |
                 GetBValue(request.rgbResult);
        apply();
    }
}

static void restore_defaults(void)
{
    if (MessageBoxW(window, text(TEXT_RESET_QUESTION), L"Pulsium",
                    MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
        return;
    reset_appearance(&settings);
    for (int i = 0; i < devices.count; i++) {
        devices.items[i].hidden = FALSE;
        devices.items[i].kind = devices.items[i].detected_kind;
        lstrcpyW(devices.items[i].name, devices.items[i].original_name);
    }
    save_settings(&settings);
    store_devices();
}

static void on_row(const Row *row, int option)
{
    switch (row->kind) {
    case ROW_TOGGLE:
        *setting(row) = !*setting(row);
        apply();
        break;
    case ROW_CHOICE:
        *setting(row) = row->values[option];
        apply();
        if (setting(row) == &settings.language)
            set_language(settings.language);
        break;
    case ROW_COLOR:
        if (option) {
            *setting(row) = COLOR_AUTOMATIC;
            apply();
        } else {
            choose_color(setting(row));
        }
        break;
    case ROW_AUTOSTART:
        set_autostart(!autostart_enabled());
        break;
    case ROW_REPORT:
        open_report();
        return;
    case ROW_RESET:
        restore_defaults();
        break;
    case ROW_QUIT:
        tell_main(WM_CLOSE);
        DestroyWindow(window);
        return;
    default:
        return;
    }
    build_page();
}

static void move_device(int step)
{
    int from = selected_device(), to = from + step;
    Device moved;

    if (from < 0 || to < 0 || to >= devices.count)
        return;
    moved = devices.items[from];
    devices.items[from] = devices.items[to];
    devices.items[to] = moved;
    fill_devices(to);
    store_devices();
}

static void rename_device(void)
{
    int selected = selected_device();
    wchar_t name[NAME_CHARS];
    const wchar_t *start = name;

    if (loading || selected < 0)
        return;
    GetDlgItemTextW(window, ID_NAME, name, NAME_CHARS);
    while (*start == L' ')
        start++;
    lstrcpynW(devices.items[selected].name, *start ? start : devices.items[selected].original_name,
              NAME_CHARS);
    InvalidateRect(GetDlgItem(window, ID_LIST), NULL, FALSE);
    store_devices();
}

static void on_command(int id, int event)
{
    int selected = selected_device();

    if (id == IDCANCEL) {
        DestroyWindow(window);
    } else if (id == ID_LIST) {
        if (event == LBN_SELCHANGE)
            show_selected_device();
    } else if (id == ID_NAME) {
        if (event == EN_CHANGE)
            rename_device();
    } else if (event != BN_CLICKED) {
        return;
    } else if (id >= ID_PAGE && id < ID_PAGE + PAGE_COUNT) {
        page = (Page)(id - ID_PAGE);
        build_page();
    } else if (id == ID_REFRESH) {
        tell_main(WM_CUSTOMIZE_REFRESH);
    } else if ((id == ID_TRAY_LOWEST || id == ID_TRAY_THIS) && selected >= 0) {
        lstrcpynW(settings.pinned, id == ID_TRAY_THIS ? devices.items[selected].id : L"", ID_CHARS);
        apply();
        show_selected_device();
    } else if (id == ID_UP || id == ID_DOWN) {
        move_device(id == ID_UP ? -1 : 1);
    } else if (id >= ID_KIND && id < ID_KIND + (int)ARRAYSIZE(kinds) && selected >= 0) {
        devices.items[selected].kind = kinds[id - ID_KIND];
        store_devices();
        show_selected_device();
        InvalidateRect(GetDlgItem(window, ID_LIST), NULL, FALSE);
    } else if (id >= ID_ROW && id < ID_ROW + (int)ARRAYSIZE(rows) * ROW_STRIDE) {
        on_row(&rows[(id - ID_ROW) / ROW_STRIDE], (id - ID_ROW) % ROW_STRIDE);
    }
}

static void on_slider(HWND slider)
{
    int index = (GetDlgCtrlID(slider) - ID_ROW) / ROW_STRIDE;
    DWORD value = (DWORD)SendMessageW(slider, TBM_GETPOS, 0, 0);
    RECT area = area_of(CONTENT_LEFT + CONTENT_WIDTH - CARD_PADDING - 58, CARD_TOP, 60,
                        ROW_HEIGHT * 10);

    if (index < 0 || index >= (int)ARRAYSIZE(rows) || *setting(&rows[index]) == value)
        return;
    *setting(&rows[index]) = value;
    InvalidateRect(window, &area, FALSE);
    InvalidateRect(slider, NULL, FALSE);
    apply();
}

static void receive_devices(const COPYDATASTRUCT *data)
{
    int selected = page == PAGE_DEVICES ? selected_device() : 0;

    if (data->dwData != DEVICES_MESSAGE || data->cbData != sizeof devices)
        return;
    CopyMemory(&devices, data->lpData, sizeof devices);
    received = TRUE;
    devices.count = max(0, min(devices.count, MAX_DEVICES));
    if (page == PAGE_DEVICES) {
        RECT list = area_of(CONTENT_LEFT, CARD_TOP, CONTENT_WIDTH, DEVICE_LIST_HEIGHT + 12);
        InvalidateRect(window, &list, FALSE);
        fill_devices(selected);
    }
    refresh_preview();
}

static void resize_window(const RECT *suggested)
{
    DWORD style = (DWORD)GetWindowLongPtrW(window, GWL_STYLE);
    RECT frame = {0, 0, px(WINDOW_WIDTH), px(WINDOW_HEIGHT)};
    int width, height;

    AdjustWindowRectExForDpi(&frame, style, FALSE, 0, dpi);
    width = frame.right - frame.left;
    height = frame.bottom - frame.top;
    if (suggested) {
        SetWindowPos(window, NULL, suggested->left, suggested->top, width, height,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    } else {
        MONITORINFO monitor = {.cbSize = sizeof monitor};
        GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &monitor);
        SetWindowPos(window, NULL,
                     max(monitor.rcWork.left, (monitor.rcWork.left + monitor.rcWork.right - width) / 2),
                     max(monitor.rcWork.top, (monitor.rcWork.top + monitor.rcWork.bottom - height) / 2),
                     width, height, SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

static LRESULT color_control(HDC dc, DWORD back, HBRUSH brush)
{
    SetTextColor(dc, to_colorref(theme.text));
    SetBkColor(dc, to_colorref(back));
    return (LRESULT)brush;
}

static LRESULT CALLBACK customize_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint_window();
        return 0;
    case WM_COMMAND:
        on_command(LOWORD(wparam), HIWORD(wparam));
        return 0;
    case WM_HSCROLL:
        on_slider((HWND)lparam);
        return 0;
    case WM_NOTIFY:
        if (((const NMHDR *)lparam)->code == NM_CUSTOMDRAW)
            return draw_slider((const NMCUSTOMDRAW *)lparam);
        break;
    case WM_DRAWITEM:
        if (wparam == ID_LIST)
            draw_device((const DRAWITEMSTRUCT *)lparam);
        else
            draw_button((const DRAWITEMSTRUCT *)lparam);
        return TRUE;
    case WM_CTLCOLORLISTBOX:
        return color_control((HDC)wparam, theme.card, card_brush);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        return color_control((HDC)wparam, theme.control, control_brush);
    case WM_COPYDATA:
        receive_devices((const COPYDATASTRUCT *)lparam);
        return TRUE;
    case WM_SETTINGCHANGE:
        if (lparam && !lstrcmpW((const wchar_t *)lparam, L"ImmersiveColorSet")) {
            load_theme();
            build_page();
        }
        break;
    case WM_DPICHANGED:
        dpi = HIWORD(wparam);
        create_fonts();
        resize_window((const RECT *)lparam);
        build_page();
        return 0;
    case WM_CUSTOMIZE_EXIT:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int run_customize(HINSTANCE instance)
{
    const INITCOMMONCONTROLSEX classes = {sizeof classes, ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
    HMODULE controls = LoadLibraryW(L"comctl32.dll");
    InitControls initialize_controls =
        controls ? (InitControls)(void *)GetProcAddress(controls, "InitCommonControlsEx") : NULL;
    HWND existing = FindWindowW(CUSTOMIZE_WINDOW_CLASS, NULL), main_window;
    WNDCLASSW window_class = {
        .lpfnWndProc = customize_proc,
        .hInstance = instance,
        .hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1)),
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .lpszClassName = CUSTOMIZE_WINDOW_CLASS,
    };
    MSG message;

    if (existing) {
        ShowWindow(existing, SW_RESTORE);
        SetForegroundWindow(existing);
        return 0;
    }
    if (!initialize_controls || !initialize_controls(&classes) || !RegisterClassW(&window_class))
        return 1;

    load_settings(&settings);
    set_language(settings.language);
    window = CreateWindowExW(WS_EX_CONTROLPARENT, CUSTOMIZE_WINDOW_CLASS, L"Pulsium",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN,
                             CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, NULL, NULL, instance, NULL);
    if (!window)
        return 1;
    dpi = GetDpiForWindow(window);
    create_fonts();
    load_theme();
    resize_window(NULL);
    build_page();
    ShowWindow(window, SW_SHOWNORMAL);
    SetForegroundWindow(window);
    main_window = FindWindowW(MAIN_WINDOW_CLASS, NULL);
    if (main_window)
        PostMessageW(main_window, WM_CUSTOMIZE_OPENED, (WPARAM)window, 0);

    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return 0;
}
