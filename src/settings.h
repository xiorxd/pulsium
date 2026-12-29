#ifndef PULSIUM_SETTINGS_H
#define PULSIUM_SETTINGS_H

#include "device.h"

#define COLOR_AUTOMATIC 0xFF000000

enum { STYLE_PERCENT, STYLE_BATTERY, STYLE_RING, STYLE_TEXT, STYLE_ICON };
enum { NAME_BESIDE, NAME_ABOVE };
enum { MARK_PLUS, MARK_BOLT, MARK_NONE };
enum { BACKGROUND_NONE, BACKGROUND_SHARED, BACKGROUND_SEPARATE };
enum { COLORS_SIMPLE, COLORS_BY_LEVEL };
enum { TINT_ALL, TINT_ICON, TINT_VALUE };
enum { LANGUAGE_AUTOMATIC, LANGUAGE_TURKISH, LANGUAGE_ENGLISH };

typedef struct {
    DWORD interval_minutes;
    DWORD alert_percent;
    DWORD alert_full;
    DWORD language;
    DWORD right_click_menu;

    DWORD show_widget;
    DWORD style;
    DWORD icon_size;
    DWORD text_size;
    DWORD weight;
    DWORD spacing;
    DWORD offset;
    DWORD background;
    DWORD background_opacity;
    DWORD corner_radius;

    DWORD show_names;
    DWORD name_position;
    DWORD name_length;
    DWORD percent_sign;
    DWORD charge_mark;
    DWORD separators;
    DWORD refresh_button;
    DWORD hide_asleep;
    DWORD asleep_opacity;

    DWORD color_mode;
    DWORD tint;
    DWORD low_percent;
    DWORD medium_percent;
    DWORD color_text;
    DWORD color_good;
    DWORD color_medium;
    DWORD color_low;
    DWORD color_charging;
    DWORD color_background;

    wchar_t pinned[ID_CHARS];
} Settings;

void load_settings(Settings *settings);
void save_settings(const Settings *settings);
void reset_appearance(Settings *settings);
void setting_range(const Settings *settings, const DWORD *value, DWORD *low, DWORD *high);

void save_device_preferences(const Device *device, DWORD order);
void apply_device_preferences(DeviceList *list);

typedef struct {
    DWORD model;
    DWORD level;
    wchar_t path[MAX_PATH];
} DeviceMemory;

BOOL load_device_memory(const wchar_t *id, DeviceMemory *memory);
void save_device_memory(const wchar_t *id, const DeviceMemory *memory);

BOOL taskbar_is_light(void);
BOOL apps_are_light(void);
DWORD resolve_color(const Settings *settings, const DWORD *color);

#define BACKGROUND_ARGUMENT L"--background"

BOOL autostart_enabled(void);
void set_autostart(BOOL enabled);

#endif
