#include "bar.h"
#include "text.h"

#define MAX_ITEMS 8
#define EDGE_GAP 8
#define PART_GAP 5
#define PILL_PADDING 8
#define PILL_MARGIN 5
#define ROW_HEIGHT 26
#define BATTERY_WIDTH 24
#define BATTERY_HEIGHT 11
#define RING_SIZE 24
#define REFRESH_WIDTH 26
#define NO_LEVEL (-1)

typedef struct {
    wchar_t icon[2];
    wchar_t name[NAME_CHARS + 2];
    wchar_t value[24];
    int level;
    BOOL bolt;
    DWORD icon_color;
    DWORD value_color;
    int alpha;
    int icon_width;
    int name_width;
    int value_width;
    int bolt_width;
    int width;
} Item;

typedef struct {
    const Settings *settings;
    HDC dc;
    HFONT icon_font;
    HFONT ring_font;
    HFONT text_font;
    HFONT name_font;
    HFONT bolt_font;
    UINT dpi;
    UINT icon_scale;
    UINT text_scale;
    BOOL vertical;
    BOOL stacked;
    int count;
    Item items[MAX_ITEMS];
    SIZE size;
} Bar;

wchar_t kind_glyph(DeviceKind kind)
{
    switch (kind) {
    case KIND_MOUSE:
        return 0xE962;
    case KIND_KEYBOARD:
        return 0xE765;
    case KIND_HEADSET:
        return 0xE7F6;
    case KIND_GAMEPAD:
        return 0xE7FC;
    default:
        return 0xE702;
    }
}

static DWORD level_color(const Settings *settings, const Device *device)
{
    DWORD battery = (DWORD)device->battery;

    if (!device->connected || (device->battery == BATTERY_UNKNOWN && !device->charging))
        return resolve_color(settings, &settings->color_text);
    if (device->charging)
        return resolve_color(settings, &settings->color_charging);
    if (battery <= settings->low_percent)
        return resolve_color(settings, &settings->color_low);
    if (settings->color_mode == COLORS_SIMPLE)
        return resolve_color(settings, &settings->color_text);
    return resolve_color(settings, battery <= settings->medium_percent ? &settings->color_medium
                                                                       : &settings->color_good);
}

static void shorten(wchar_t *target, const wchar_t *name, int limit)
{
    int length = lstrlenW(name);

    if (length <= limit) {
        lstrcpyW(target, name);
        return;
    }
    lstrcpynW(target, name, limit + 1);
    while (limit > 0 && target[limit - 1] == L' ')
        limit--;
    lstrcpyW(target + limit, L"…");
}

static void describe(Bar *bar, Item *item, const Device *device)
{
    const Settings *settings = bar->settings;
    BOOL known = device->battery != BATTERY_UNKNOWN;
    BOOL charging = device->connected && device->charging;
    DWORD plain = resolve_color(settings, &settings->color_text), color = level_color(settings, device);

    ZeroMemory(item, sizeof *item);
    item->level = NO_LEVEL;
    item->alpha = device->connected ? 255 : (int)settings->asleep_opacity * 255 / 100;
    item->icon_color = settings->tint == TINT_VALUE ? plain : color;
    item->value_color = settings->tint == TINT_ICON ? plain : color;
    if (settings->style != STYLE_TEXT)
        item->icon[0] = kind_glyph(device->kind);
    if (settings->show_names)
        shorten(item->name, device->name, (int)settings->name_length);

    if (settings->style == STYLE_BATTERY || settings->style == STYLE_RING)
        item->level = known ? device->battery : 0;
    if (settings->style == STYLE_PERCENT || settings->style == STYLE_TEXT ||
        (settings->style == STYLE_RING && bar->stacked)) {
        if (!known)
            lstrcpyW(item->value, charging ? L"" : L"–");
        else if (settings->percent_sign)
            format_percent(device->battery, item->value);
        else
            wsprintfW(item->value, L"%d", device->battery);
    }
    if (charging && settings->charge_mark == MARK_PLUS && settings->style != STYLE_ICON)
        lstrcatW(item->value, L"+");
    item->bolt = charging && settings->charge_mark == MARK_BOLT;
}

static void collect(Bar *bar, const DeviceList *devices)
{
    const Settings *settings = bar->settings;

    for (int i = 0; i < devices->count && bar->count < MAX_ITEMS; i++) {
        const Device *device = &devices->items[i];
        if (!device->hidden && (device->connected || (device->has_receiver && !settings->hide_asleep)))
            describe(bar, &bar->items[bar->count++], device);
    }
    if (!bar->count) {
        Item *item = &bar->items[bar->count++];
        ZeroMemory(item, sizeof *item);
        item->level = NO_LEVEL;
        item->icon[0] = 0xE996;
        item->icon_color = resolve_color(settings, &settings->color_text);
        item->alpha = (int)settings->asleep_opacity * 255 / 100;
    }
}

static BOOL has_ring(const Bar *bar, const Item *item)
{
    return bar->settings->style == STYLE_RING && item->level != NO_LEVEL;
}

static BOOL has_battery(const Bar *bar, const Item *item)
{
    return bar->settings->style == STYLE_BATTERY && item->level != NO_LEVEL;
}

static int padding(const Bar *bar)
{
    return bar->settings->background == BACKGROUND_NONE ? 0 : MulDiv(PILL_PADDING, bar->dpi, 96);
}

static void measure_item(Bar *bar, Item *item)
{
    int gap = MulDiv(PART_GAP, bar->text_scale, 96), text;

    if (has_ring(bar, item))
        item->icon_width = MulDiv(RING_SIZE, bar->icon_scale, 96);
    else if (item->icon[0])
        item->icon_width = text_size(bar->dc, bar->icon_font, item->icon).cx;
    if (item->bolt)
        item->bolt_width = text_size(bar->dc, bar->bolt_font, L"\xE945").cx;
    item->name_width = text_size(bar->dc, bar->stacked ? bar->name_font : bar->text_font, item->name).cx;
    item->value_width = text_size(bar->dc, bar->text_font, item->value).cx;
    if (has_battery(bar, item))
        item->value_width += MulDiv(BATTERY_WIDTH, bar->icon_scale, 96);

    if (bar->stacked && item->name[0])
        text = max(item->name_width, item->value_width + item->bolt_width);
    else
        text = item->name_width + item->value_width + item->bolt_width +
               (item->name_width && item->value_width ? gap : 0);
    item->width = item->icon_width + text + (item->icon_width && text ? gap : 0);
}

static Bar *open_bar(const DeviceList *devices, const Settings *settings, SIZE taskbar, UINT dpi)
{
    static const int weights[] = {FW_NORMAL, FW_SEMIBOLD, FW_BOLD};
    Bar *bar = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *bar);
    int gap, edge, separate;

    if (!bar)
        return NULL;
    bar->settings = settings;
    bar->dpi = dpi;
    bar->icon_scale = dpi * settings->icon_size / 100;
    bar->text_scale = dpi * settings->text_size / 100;
    bar->vertical = taskbar.cy > taskbar.cx;
    bar->stacked = settings->show_names && settings->name_position == NAME_ABOVE;
    bar->dc = CreateCompatibleDC(NULL);
    bar->icon_font = make_font(MulDiv(16, bar->icon_scale, 96), FW_NORMAL, L"Segoe MDL2 Assets");
    bar->ring_font = make_font(MulDiv(11, bar->icon_scale, 96), FW_NORMAL, L"Segoe MDL2 Assets");
    bar->bolt_font = make_font(MulDiv(10, bar->text_scale, 96), FW_NORMAL, L"Segoe MDL2 Assets");
    bar->text_font = make_font(MulDiv(12, bar->text_scale, 96), weights[settings->weight], L"Segoe UI");
    bar->name_font = make_font(MulDiv(10, bar->text_scale, 96), FW_NORMAL, L"Segoe UI");
    collect(bar, devices);

    gap = MulDiv((int)settings->spacing, dpi, 96);
    edge = MulDiv(EDGE_GAP, dpi, 96);
    separate = settings->background == BACKGROUND_SEPARATE ? 2 * padding(bar) : 0;
    bar->size.cx = bar->vertical ? taskbar.cx : 2 * edge;
    bar->size.cy = bar->vertical ? 0 : taskbar.cy;
    if (settings->background == BACKGROUND_SHARED && !bar->vertical)
        bar->size.cx += 2 * padding(bar);
    for (int i = 0; i < bar->count; i++) {
        measure_item(bar, &bar->items[i]);
        if (bar->vertical)
            bar->size.cy += MulDiv(ROW_HEIGHT, max(bar->icon_scale, bar->text_scale), 96) +
                            (bar->stacked ? MulDiv(12, bar->text_scale, 96) : 0);
        else
            bar->size.cx += bar->items[i].width + separate + (i ? gap : 0);
    }
    if (settings->refresh_button) {
        if (bar->vertical)
            bar->size.cy += MulDiv(REFRESH_WIDTH, bar->icon_scale, 96);
        else
            bar->size.cx += MulDiv(REFRESH_WIDTH, bar->icon_scale, 96);
    }
    return bar;
}

static void close_bar(Bar *bar)
{
    DeleteObject(bar->icon_font);
    DeleteObject(bar->ring_font);
    DeleteObject(bar->bolt_font);
    DeleteObject(bar->text_font);
    DeleteObject(bar->name_font);
    DeleteDC(bar->dc);
    HeapFree(GetProcessHeap(), 0, bar);
}

static void draw_battery(Canvas *canvas, const Bar *bar, const Item *item, int left, int middle)
{
    float unit = (float)bar->icon_scale / 96;
    float width = (BATTERY_WIDTH - 3) * unit, height = BATTERY_HEIGHT * unit;
    float line = unit < 1 ? 1 : unit * 1.2f, inset = line + unit;
    Box frame = {(float)left, (float)middle - height / 2, width, height};
    Box tip = {frame.x + width + unit * 0.6f, (float)middle - height / 5, 1.6f * unit, height * 0.4f};
    Box fill = {frame.x + inset, frame.y + inset, (width - 2 * inset) * (float)item->level / 100,
                height - 2 * inset};

    paint_frame(canvas, frame, 3 * unit, line, item->value_color, item->alpha);
    paint_box(canvas, tip, unit, item->value_color, item->alpha);
    if (item->level > 0) {
        if (fill.width < 1.5f * unit)
            fill.width = 1.5f * unit;
        paint_box(canvas, fill, 1.2f * unit, item->value_color, item->alpha);
    }
}

static void draw_icon(Canvas *canvas, const Bar *bar, const Item *item, RECT area)
{
    const UINT format = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP;

    area.right = area.left + item->icon_width;
    if (has_ring(bar, item)) {
        float unit = (float)bar->icon_scale / 96, radius = RING_SIZE * unit / 2;
        float x = (float)(area.left + area.right) / 2, y = (float)(area.top + area.bottom) / 2;
        paint_ring(canvas, x, y, radius, 2.4f * unit, 1, item->icon_color, item->alpha / 4);
        paint_ring(canvas, x, y, radius, 2.4f * unit, (float)item->level / 100, item->icon_color,
                   item->alpha);
        paint_text(canvas, bar->ring_font, item->icon, area, format, item->icon_color, item->alpha);
    } else {
        paint_text(canvas, bar->icon_font, item->icon, area, format, item->icon_color, item->alpha);
    }
}

static void draw_value(Canvas *canvas, const Bar *bar, const Item *item, RECT area)
{
    const UINT format = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP;

    if (has_battery(bar, item)) {
        draw_battery(canvas, bar, item, area.left, (area.top + area.bottom) / 2);
        area.left += MulDiv(BATTERY_WIDTH, bar->icon_scale, 96);
        paint_text(canvas, bar->text_font, item->value, area, format, item->value_color, item->alpha);
        area.left += item->value_width - MulDiv(BATTERY_WIDTH, bar->icon_scale, 96);
    } else {
        paint_text(canvas, bar->text_font, item->value, area, format, item->value_color, item->alpha);
        area.left += item->value_width;
    }
    if (item->bolt)
        paint_text(canvas, bar->bolt_font, L"\xE945", area, format, item->value_color, item->alpha);
}

static void draw_item(Canvas *canvas, const Bar *bar, const Item *item, RECT area)
{
    const UINT format = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP;
    DWORD plain = resolve_color(bar->settings, &bar->settings->color_text);
    int gap = MulDiv(PART_GAP, bar->text_scale, 96);
    BOOL has_value = item->value_width || item->bolt_width;

    if (item->icon_width) {
        draw_icon(canvas, bar, item, area);
        area.left += item->icon_width + gap;
    }
    if (bar->stacked && item->name[0] && has_value) {
        RECT top = area, bottom = area;
        int middle = (area.top + area.bottom) / 2, line = MulDiv(14, bar->text_scale, 96);
        top.top = middle - line;
        top.bottom = middle + MulDiv(1, bar->text_scale, 96);
        bottom.top = middle;
        bottom.bottom = middle + line;
        paint_text(canvas, bar->name_font, item->name, top, format, plain, item->alpha * 4 / 5);
        draw_value(canvas, bar, item, bottom);
        return;
    }
    if (item->name[0]) {
        paint_text(canvas, bar->stacked ? bar->name_font : bar->text_font, item->name, area, format,
                   plain, item->alpha);
        area.left += item->name_width + (item->value_width ? gap : 0);
    }
    draw_value(canvas, bar, item, area);
}

static void draw_background(Canvas *canvas, const Bar *bar, RECT area)
{
    const Settings *settings = bar->settings;

    paint_box(canvas, box_of(&area), (float)MulDiv((int)settings->corner_radius, bar->dpi, 96),
              resolve_color(settings, &settings->color_background),
              (int)settings->background_opacity * 255 / 100);
}

SIZE bar_measure(const DeviceList *devices, const Settings *settings, SIZE taskbar, UINT dpi)
{
    Bar *bar = open_bar(devices, settings, taskbar, dpi);
    SIZE size = {1, 1};

    if (bar) {
        size = bar->size;
        close_bar(bar);
    }
    return size;
}

RECT bar_refresh_area(const Settings *settings, SIZE bar, BOOL vertical, UINT dpi)
{
    int extent = MulDiv(REFRESH_WIDTH, dpi * settings->icon_size / 100, 96);
    int edge = vertical ? 0 : MulDiv(EDGE_GAP, dpi, 96) / 2;
    RECT area = {0, 0, 0, 0};

    if (!settings->refresh_button)
        return area;
    if (settings->background == BACKGROUND_SHARED && !vertical)
        edge += MulDiv(PILL_PADDING, dpi, 96);
    if (vertical)
        SetRect(&area, 0, bar.cy - extent, bar.cx, bar.cy);
    else
        SetRect(&area, bar.cx - edge - extent, 0, bar.cx - edge, bar.cy);
    return area;
}

static void draw_refresh(Canvas *canvas, const Bar *bar, POINT origin, RefreshState state)
{
    const Settings *settings = bar->settings;
    RECT area = bar_refresh_area(settings, bar->size, bar->vertical, bar->dpi);
    DWORD color = resolve_color(settings, &settings->color_text);
    int size = MulDiv(REFRESH_WIDTH, bar->icon_scale, 96);
    HFONT font = make_font(MulDiv(12, bar->icon_scale, 96), FW_NORMAL, L"Segoe MDL2 Assets");

    OffsetRect(&area, origin.x, origin.y);
    if (state == REFRESH_HOVERED) {
        Box box = {(float)(area.left + area.right - size) / 2, (float)(area.top + area.bottom - size) / 2,
                   (float)size, (float)size};
        paint_box(canvas, box, (float)MulDiv(5, bar->dpi, 96), color, 40);
    }
    paint_text(canvas, font, L"\xE72C", area, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP, color,
               state == REFRESH_BUSY ? 80 : state == REFRESH_HOVERED ? 255 : 190);
    DeleteObject(font);
}

void bar_draw(Canvas *canvas, POINT origin, const DeviceList *devices, const Settings *settings,
              SIZE taskbar, UINT dpi, RefreshState refresh)
{
    Bar *bar = open_bar(devices, settings, taskbar, dpi);
    int edge, gap, margin, inner, x, y, refresh_extent;

    if (!bar)
        return;
    edge = MulDiv(EDGE_GAP, dpi, 96);
    gap = MulDiv((int)settings->spacing, dpi, 96);
    margin = MulDiv(PILL_MARGIN, dpi, 96);
    inner = padding(bar);
    refresh_extent = settings->refresh_button ? MulDiv(REFRESH_WIDTH, bar->icon_scale, 96) : 0;
    x = origin.x + edge;
    y = origin.y;

    if (settings->background == BACKGROUND_SHARED) {
        RECT pill = {origin.x + (bar->vertical ? 3 : edge), origin.y + (bar->vertical ? 0 : margin),
                     origin.x + bar->size.cx - (bar->vertical ? 3 : edge),
                     origin.y + bar->size.cy - (bar->vertical ? 0 : margin)};
        draw_background(canvas, bar, pill);
        x += bar->vertical ? 0 : inner;
    }
    for (int i = 0; i < bar->count; i++) {
        const Item *item = &bar->items[i];
        int height = bar->vertical ? (bar->size.cy - refresh_extent) / bar->count : bar->size.cy;
        RECT area = {x, y, x + item->width, y + height};

        if (bar->vertical) {
            area.left = origin.x + max(0, (bar->size.cx - item->width) / 2);
            area.right = area.left + item->width;
        } else if (settings->background == BACKGROUND_SEPARATE) {
            RECT pill = {x, y + margin, x + item->width + 2 * inner, y + height - margin};
            draw_background(canvas, bar, pill);
            OffsetRect(&area, inner, 0);
            x += 2 * inner;
        }
        if (settings->separators && i && !bar->vertical) {
            float middle = (float)(area.left - (settings->background == BACKGROUND_SEPARATE ? inner : 0)) -
                           (float)gap / 2;
            Box line = {middle - 0.5f, (float)y + (float)height * 0.3f, (float)max(1, dpi / 96),
                        (float)height * 0.4f};
            paint_box(canvas, line, 0, resolve_color(settings, &settings->color_text), 70);
        }
        draw_item(canvas, bar, item, area);
        if (bar->vertical)
            y += height;
        else
            x += item->width + gap;
    }
    if (settings->refresh_button)
        draw_refresh(canvas, bar, origin, refresh);
    close_bar(bar);
}
