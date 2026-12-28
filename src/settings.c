#include "settings.h"

#define APP_KEY L"Software\\Pulsium"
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

void load_settings(Settings *settings)
{
    DWORD size = sizeof settings->pinned;

    settings->interval_minutes = read_number(L"IntervalMinutes", 5, 1, 1440);
    settings->alert_percent = read_number(L"AlertPercent", 20, 0, 100);
    settings->show_widget = read_number(L"ShowOnTaskbar", 1, 0, 1);
    if (RegGetValueW(HKEY_CURRENT_USER, APP_KEY, L"PinnedDevice", RRF_RT_REG_SZ, NULL,
                     settings->pinned, &size))
        settings->pinned[0] = L'\0';
}

void save_settings(const Settings *settings)
{
    write_number(L"IntervalMinutes", settings->interval_minutes);
    write_number(L"AlertPercent", settings->alert_percent);
    write_number(L"ShowOnTaskbar", settings->show_widget);
    write_string(APP_KEY, L"PinnedDevice", settings->pinned);
}

BOOL autostart_enabled(void)
{
    return RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, RUN_VALUE, RRF_RT_REG_SZ,
                        NULL, NULL, NULL) == ERROR_SUCCESS;
}

void set_autostart(BOOL enabled)
{
    wchar_t path[MAX_PATH], command[MAX_PATH + 2];
    DWORD length;

    if (!enabled) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, RUN_VALUE);
        return;
    }
    length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return;
    wsprintfW(command, L"\"%s\"", path);
    write_string(RUN_KEY, RUN_VALUE, command);
}
