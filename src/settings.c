#include "settings.h"

#include <stddef.h>

#define APP_KEY L"Software\\Pulsium"
#define DEVICES_KEY APP_KEY L"\\Devices\\"
#define RUN_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define RUN_VALUE L"Pulsium"

static DWORD read_number(const wchar_t *name, DWORD fallback, DWORD low, DWORD high)
{
    DWORD value, size = sizeof value;

    if (RegGetValueW(HKEY_CURRENT_USER, APP_KEY, name, RRF_RT_REG_DWORD, NULL, &value, &size) ||
        value < low || value > high)
        return fallback;
    return value;
}

static void write_number(const wchar_t *name, DWORD value)
{
    RegSetKeyValueW(HKEY_CURRENT_USER, APP_KEY, name, REG_DWORD, &value, sizeof value);
}

static void write_string(const wchar_t *key, const wchar_t *name, const wchar_t *value)
{
    RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, value,
                    (DWORD)((lstrlenW(value) + 1) * sizeof *value));
}

typedef struct {
    const wchar_t *name;
    size_t offset;
    DWORD fallback;
    DWORD low;
    DWORD high;
    BOOL general;
} Field;

#define FIELD(name, member, fallback, low, high) {name, offsetof(Settings, member), fallback, low, high, FALSE}
#define GENERAL(name, member, fallback, low, high) {name, offsetof(Settings, member), fallback, low, high, TRUE}
#define COLOR(name, member) FIELD(name, member, COLOR_AUTOMATIC, 0, 0xFFFFFF)

static const Field fields[] = {
    GENERAL(L"IntervalMinutes", interval_minutes, 5, 1, 1440),
    GENERAL(L"AlertPercent", alert_percent, 20, 0, 100),
    GENERAL(L"AlertFull", alert_full, 0, 0, 1),
    GENERAL(L"Language", language, LANGUAGE_AUTOMATIC, 0, LANGUAGE_ENGLISH),
    GENERAL(L"RightClickMenu", right_click_menu, 0, 0, 1),
    FIELD(L"ShowOnTaskbar", show_widget, 1, 0, 1),
    FIELD(L"Style", style, STYLE_PERCENT, 0, STYLE_ICON),
    FIELD(L"IconSize", icon_size, 100, 70, 160),
    FIELD(L"TextSize", text_size, 100, 70, 160),
    FIELD(L"Weight", weight, 0, 0, 2),
    FIELD(L"Spacing", spacing, 12, 0, 40),
    FIELD(L"Offset", offset, 0, 0, 800),
    FIELD(L"Background", background, BACKGROUND_NONE, 0, BACKGROUND_SEPARATE),
    FIELD(L"BackgroundOpacity", background_opacity, 15, 5, 100),
    FIELD(L"CornerRadius", corner_radius, 8, 0, 20),
    FIELD(L"ShowNames", show_names, 0, 0, 1),
    FIELD(L"NamePosition", name_position, NAME_BESIDE, 0, NAME_ABOVE),
    FIELD(L"NameLength", name_length, 16, 4, 30),
    FIELD(L"PercentSign", percent_sign, 1, 0, 1),
    FIELD(L"ChargeMark", charge_mark, MARK_BOLT, 0, MARK_NONE),
    FIELD(L"Separators", separators, 0, 0, 1),
    FIELD(L"RefreshButton", refresh_button, 1, 0, 1),
    FIELD(L"HideAsleep", hide_asleep, 0, 0, 1),
    FIELD(L"AsleepOpacity", asleep_opacity, 45, 15, 100),
    FIELD(L"ColorMode", color_mode, COLORS_SIMPLE, 0, COLORS_BY_LEVEL),
    FIELD(L"Tint", tint, TINT_ALL, 0, TINT_VALUE),
    FIELD(L"LowPercent", low_percent, 20, 5, 50),
    FIELD(L"MediumPercent", medium_percent, 50, 20, 90),
    COLOR(L"ColorText", color_text),
    COLOR(L"ColorGood", color_good),
    COLOR(L"ColorMedium", color_medium),
    COLOR(L"ColorLow", color_low),
    COLOR(L"ColorCharging", color_charging),
    COLOR(L"ColorBackground", color_background),
};

static DWORD *value_of(const Settings *settings, const Field *field)
{
    return (DWORD *)((BYTE *)settings + field->offset);
}

void load_settings(Settings *settings)
{
    DWORD size = sizeof settings->pinned;

    for (int i = 0; i < (int)ARRAYSIZE(fields); i++)
        *value_of(settings, &fields[i]) = read_number(fields[i].name, fields[i].fallback, fields[i].low,
                                                      fields[i].high);
    if (RegGetValueW(HKEY_CURRENT_USER, APP_KEY, L"PinnedDevice", RRF_RT_REG_SZ, NULL,
                     settings->pinned, &size))
        settings->pinned[0] = L'\0';
}

void save_settings(const Settings *settings)
{
    for (int i = 0; i < (int)ARRAYSIZE(fields); i++)
        write_number(fields[i].name, *value_of(settings, &fields[i]));
    write_string(APP_KEY, L"PinnedDevice", settings->pinned);
}

void reset_appearance(Settings *settings)
{
    for (int i = 0; i < (int)ARRAYSIZE(fields); i++)
        if (!fields[i].general)
            *value_of(settings, &fields[i]) = fields[i].fallback;
}

void setting_range(const Settings *settings, const DWORD *value, DWORD *low, DWORD *high)
{
    for (int i = 0; i < (int)ARRAYSIZE(fields); i++) {
        if (value_of(settings, &fields[i]) == value) {
            *low = fields[i].low;
            *high = fields[i].high;
        }
    }
}

static void device_key(const wchar_t *id, wchar_t key[ID_CHARS + 32])
{
    int length = wsprintfW(key, L"%s", DEVICES_KEY);

    lstrcpynW(key + length, id, ID_CHARS);
    for (wchar_t *c = key + length; *c; c++)
        if (*c == L'\\')
            *c = L'|';
}

void save_device_preferences(const Device *device, DWORD order)
{
    wchar_t key[ID_CHARS + 32];
    DWORD hidden = device->hidden != 0, kind = device->kind;

    device_key(device->id, key);
    RegSetKeyValueW(HKEY_CURRENT_USER, key, L"Order", REG_DWORD, &order, sizeof order);
    RegSetKeyValueW(HKEY_CURRENT_USER, key, L"Hidden", REG_DWORD, &hidden, sizeof hidden);
    if (device->kind != device->detected_kind)
        RegSetKeyValueW(HKEY_CURRENT_USER, key, L"Kind", REG_DWORD, &kind, sizeof kind);
    else
        RegDeleteKeyValueW(HKEY_CURRENT_USER, key, L"Kind");
    if (lstrcmpW(device->name, device->original_name))
        write_string(key, L"Name", device->name);
    else
        RegDeleteKeyValueW(HKEY_CURRENT_USER, key, L"Name");
}

BOOL load_device_memory(const wchar_t *id, DeviceMemory *memory)
{
    wchar_t key[ID_CHARS + 32];
    DWORD size = sizeof(DWORD), path_size = sizeof memory->path;

    ZeroMemory(memory, sizeof *memory);
    device_key(id, key);
    if (RegGetValueW(HKEY_CURRENT_USER, key, L"LastLevel", RRF_RT_REG_DWORD, NULL, &memory->level, &size) ||
        memory->level > 100)
        return FALSE;
    size = sizeof(DWORD);
    if (RegGetValueW(HKEY_CURRENT_USER, key, L"Model", RRF_RT_REG_DWORD, NULL, &memory->model, &size))
        memory->model = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, key, L"Path", RRF_RT_REG_SZ, NULL, memory->path, &path_size))
        memory->path[0] = L'\0';
    return TRUE;
}

void save_device_memory(const wchar_t *id, const DeviceMemory *memory)
{
    wchar_t key[ID_CHARS + 32];

    device_key(id, key);
    RegSetKeyValueW(HKEY_CURRENT_USER, key, L"LastLevel", REG_DWORD, &memory->level, sizeof memory->level);
    RegSetKeyValueW(HKEY_CURRENT_USER, key, L"Model", REG_DWORD, &memory->model, sizeof memory->model);
    write_string(key, L"Path", memory->path);
}

void apply_device_preferences(DeviceList *list)
{
    for (int i = 0; i < list->count; i++) {
        Device *device = &list->items[i];
        wchar_t key[ID_CHARS + 32];
        DWORD number, size = sizeof number, name_size = sizeof device->name;

        device_key(device->id, key);
        if (!device->original_name[0]) {
            lstrcpyW(device->original_name, device->name);
            device->detected_kind = device->kind;
        }
        if (RegGetValueW(HKEY_CURRENT_USER, key, L"Name", RRF_RT_REG_SZ, NULL, device->name, &name_size))
            lstrcpyW(device->name, device->original_name);
        device->order = RegGetValueW(HKEY_CURRENT_USER, key, L"Order", RRF_RT_REG_DWORD, NULL, &number,
                                     &size) ? MAX_DEVICES : number;
        size = sizeof number;
        device->kind = RegGetValueW(HKEY_CURRENT_USER, key, L"Kind", RRF_RT_REG_DWORD, NULL, &number,
                                    &size) || number > KIND_GAMEPAD ? device->detected_kind : number;
        size = sizeof number;
        device->hidden = !RegGetValueW(HKEY_CURRENT_USER, key, L"Hidden", RRF_RT_REG_DWORD, NULL,
                                       &number, &size) && number;
    }
    for (int i = 1; i < list->count; i++) {
        Device moved = list->items[i];
        int slot = i;
        for (; slot > 0 && list->items[slot - 1].order > moved.order; slot--)
            list->items[slot] = list->items[slot - 1];
        list->items[slot] = moved;
    }
}

static BOOL theme_flag(const wchar_t *name)
{
    DWORD value = 0, size = sizeof value;

    RegGetValueW(HKEY_CURRENT_USER,
                 L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", name,
                 RRF_RT_REG_DWORD, NULL, &value, &size);
    return value != 0;
}

BOOL taskbar_is_light(void)
{
    return theme_flag(L"SystemUsesLightTheme");
}

BOOL apps_are_light(void)
{
    return theme_flag(L"AppsUseLightTheme");
}

DWORD resolve_color(const Settings *settings, const DWORD *color)
{
    BOOL light = taskbar_is_light();

    if (*color != COLOR_AUTOMATIC)
        return *color;
    if (color == &settings->color_good)
        return light ? 0x0F7B0F : 0x7BD88F;
    if (color == &settings->color_medium)
        return light ? 0x9A5B00 : 0xFFC04D;
    if (color == &settings->color_low)
        return light ? 0xC42B1C : 0xFF7B70;
    if (color == &settings->color_charging)
        return light ? 0x0F7B0F : 0x6CCB5F;
    return light ? 0x000000 : 0xFFFFFF;
}

BOOL autostart_enabled(void)
{
    return RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, RUN_VALUE, RRF_RT_REG_SZ,
                        NULL, NULL, NULL) == ERROR_SUCCESS;
}

void set_autostart(BOOL enabled)
{
    wchar_t path[MAX_PATH], command[MAX_PATH + 32];
    DWORD length;

    if (!enabled) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, RUN_VALUE);
        return;
    }
    length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return;
    wsprintfW(command, L"\"%s\" %s", path, BACKGROUND_ARGUMENT);
    write_string(RUN_KEY, RUN_VALUE, command);
}
