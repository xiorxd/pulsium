#include "text.h"

static const wchar_t *const strings[TEXT_COUNT][2] = {
    [TEXT_CONTROLLER] = {L"Xbox Controller %u", L"Xbox Kontrolcüsü %u"},
    [TEXT_PERCENT] = {L"%d%%", L"%%%d"},
    [TEXT_CHARGING] = {L"charging", L"şarj oluyor"},
    [TEXT_CONNECTED] = {L"Connected", L"Bağlı"},
    [TEXT_DISCONNECTED] = {L"Not connected", L"Bağlı değil"},
    [TEXT_NO_DEVICES] = {L"No wireless devices found", L"Kablosuz cihaz bulunamadı"},
    [TEXT_SCANNING] = {L"Scanning…", L"Taranıyor…"},
    [TEXT_AUTOMATIC] = {L"Show lowest battery", L"En düşük pili göster"},
    [TEXT_REFRESH] = {L"Refresh now", L"Şimdi yenile"},
    [TEXT_ALERT] = {L"Low battery alert", L"Düşük pil uyarısı"},
    [TEXT_OFF] = {L"Off", L"Kapalı"},
    [TEXT_INTERVAL] = {L"Refresh interval", L"Yenileme aralığı"},
    [TEXT_MINUTES] = {L"%d min", L"%d dk"},
    [TEXT_AUTOSTART] = {L"Start with Windows", L"Windows ile başlat"},
    [TEXT_EXIT] = {L"Exit", L"Çıkış"},
    [TEXT_LOW_BATTERY] = {L"Low battery", L"Pil azaldı"},
    [TEXT_MOUSE] = {L"Mouse", L"Fare"},
    [TEXT_KEYBOARD] = {L"Keyboard", L"Klavye"},
    [TEXT_HEADSET] = {L"Headset", L"Kulaklık"},
    [TEXT_GAMEPAD] = {L"Controller", L"Oyun kolu"},
    [TEXT_ASLEEP] = {L"Asleep or off", L"Uykuda veya kapalı"},
    [TEXT_LAST_KNOWN] = {L"%s (last %s)", L"%s (son %s)"},
    [TEXT_WIDGET] = {L"Show on taskbar", L"Görev çubuğunda göster"},
    [TEXT_REPORT] = {L"Diagnostic report", L"Tanılama raporu"},
};

const wchar_t *text(TextId id)
{
    return strings[id][PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_TURKISH];
}

void format_percent(int percent, wchar_t out[16])
{
    wsprintfW(out, text(TEXT_PERCENT), percent);
}

void format_status(const Device *device, wchar_t out[STATUS_CHARS])
{
    wchar_t percent[16];

    if (!device->connected) {
        const wchar_t *state = text(device->has_receiver ? TEXT_ASLEEP : TEXT_DISCONNECTED);
        if (device->battery == BATTERY_UNKNOWN) {
            lstrcpyW(out, state);
        } else {
            format_percent(device->battery, percent);
            wsprintfW(out, text(TEXT_LAST_KNOWN), state, percent);
        }
    } else if (device->battery == BATTERY_UNKNOWN) {
        lstrcpyW(out, text(device->charging ? TEXT_CHARGING : TEXT_CONNECTED));
    } else {
        format_percent(device->battery, percent);
        wsprintfW(out, device->charging ? L"%s%s (%s)" : L"%s%s",
                  device->approximate ? L"~" : L"", percent, text(TEXT_CHARGING));
    }
}
