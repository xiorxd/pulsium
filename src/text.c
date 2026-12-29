#include "text.h"
#include "settings.h"

static const wchar_t *const strings[TEXT_COUNT][2] = {
    [TEXT_CONTROLLER] = {L"Xbox Controller %u", L"Xbox Kontrolcüsü %u"},
    [TEXT_PERCENT] = {L"%d%%", L"%%%d"},
    [TEXT_CHARGING] = {L"charging", L"şarj oluyor"},
    [TEXT_CONNECTED] = {L"Connected", L"Bağlı"},
    [TEXT_DISCONNECTED] = {L"Not connected", L"Bağlı değil"},
    [TEXT_NO_DEVICES] = {L"No wireless devices found", L"Kablosuz cihaz bulunamadı"},
    [TEXT_SCANNING] = {L"Scanning…", L"Taranıyor…"},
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
    [TEXT_OPEN] = {L"Open Pulsium", L"Pulsium'u aç"},
    [TEXT_BACKGROUND_HINT] = {L"Pulsium keeps running when you close this window.",
                              L"Bu pencereyi kapatsanız da Pulsium çalışmaya devam eder."},
    [TEXT_TRAY_ICON] = {L"Icon next to the clock", L"Saatin yanındaki simge"},
    [TEXT_TRAY_LOWEST] = {L"Lowest battery", L"En düşük pil"},
    [TEXT_TRAY_THIS] = {L"This device", L"Bu cihaz"},
    [TEXT_REFRESH_SHORT] = {L"Refresh", L"Yenile"},
    [TEXT_QUIT] = {L"Quit Pulsium completely", L"Pulsium'u tamamen kapat"},
    [TEXT_QUIT_SHORT] = {L"Quit", L"Çıkış"},
    [TEXT_PREVIEW] = {L"Live preview", L"Canlı önizleme"},
    [TEXT_PAGE_LOOK] = {L"Appearance", L"Görünüm"},
    [TEXT_PAGE_CONTENT] = {L"Content", L"İçerik"},
    [TEXT_PAGE_GENERAL] = {L"General", L"Genel"},
    [TEXT_STYLE] = {L"Style", L"Biçim"},
    [TEXT_STYLE_PERCENT] = {L"Percentage", L"Yüzde"},
    [TEXT_STYLE_BATTERY] = {L"Battery", L"Pil"},
    [TEXT_STYLE_RING] = {L"Ring", L"Halka"},
    [TEXT_STYLE_TEXT] = {L"Text only", L"Yalnız yazı"},
    [TEXT_STYLE_ICON] = {L"Icon only", L"Yalnız simge"},
    [TEXT_ICON_SIZE] = {L"Icon size", L"Simge boyutu"},
    [TEXT_TEXT_SIZE] = {L"Text size", L"Yazı boyutu"},
    [TEXT_WEIGHT] = {L"Text weight", L"Yazı kalınlığı"},
    [TEXT_WEIGHT_NORMAL] = {L"Normal", L"Normal"},
    [TEXT_WEIGHT_SEMIBOLD] = {L"Semibold", L"Yarı kalın"},
    [TEXT_WEIGHT_BOLD] = {L"Bold", L"Kalın"},
    [TEXT_SPACING] = {L"Space between devices", L"Cihazlar arası boşluk"},
    [TEXT_OFFSET] = {L"Distance from the tray", L"Saate uzaklık"},
    [TEXT_NONE] = {L"None", L"Yok"},
    [TEXT_BACKGROUND] = {L"Background", L"Arka plan"},
    [TEXT_BACKGROUND_SHARED] = {L"One for all", L"Tek parça"},
    [TEXT_BACKGROUND_SEPARATE] = {L"Per device", L"Cihaz başına"},
    [TEXT_BACKGROUND_OPACITY] = {L"Background opacity", L"Arka plan yoğunluğu"},
    [TEXT_CORNER_RADIUS] = {L"Corner radius", L"Köşe yuvarlaklığı"},
    [TEXT_SHOW_NAMES] = {L"Show device names", L"Cihaz adlarını göster"},
    [TEXT_NAME_POSITION] = {L"Name position", L"Adın yeri"},
    [TEXT_NAME_BESIDE] = {L"Beside", L"Yanında"},
    [TEXT_NAME_ABOVE] = {L"Above", L"Üstünde"},
    [TEXT_NAME_LENGTH] = {L"Longest name", L"En uzun ad (harf)"},
    [TEXT_PERCENT_SIGN] = {L"Show the percent sign", L"Yüzde işaretini göster"},
    [TEXT_CHARGE_MARK] = {L"Charging mark", L"Şarj işareti"},
    [TEXT_MARK_BOLT] = {L"Lightning", L"Şimşek"},
    [TEXT_MARK_PLUS] = {L"Plus", L"Artı"},
    [TEXT_SEPARATORS] = {L"Lines between devices", L"Cihazlar arasına çizgi koy"},
    [TEXT_REFRESH_BUTTON] = {L"Refresh button", L"Yenileme düğmesi"},
    [TEXT_RIGHT_CLICK_MENU] = {L"Open the menu with a right click on the bar", L"Çubuğa sağ tıklayınca menüyü aç"},
    [TEXT_HIDE_ASLEEP] = {L"Hide devices that are asleep or off", L"Uykudaki ve kapalı cihazları gizle"},
    [TEXT_ASLEEP_OPACITY] = {L"Visibility of sleeping devices", L"Uykudaki cihazların görünürlüğü"},
    [TEXT_COLORS] = {L"Colors", L"Renkler"},
    [TEXT_COLOR_MODE] = {L"Color scheme", L"Renk düzeni"},
    [TEXT_COLORS_SIMPLE] = {L"Simple", L"Sade"},
    [TEXT_COLORS_LEVEL] = {L"By battery level", L"Pil seviyesine göre"},
    [TEXT_TINT] = {L"Apply color to", L"Rengi uygula"},
    [TEXT_TINT_ALL] = {L"Everything", L"Hepsine"},
    [TEXT_TINT_ICON] = {L"Icon", L"Simgeye"},
    [TEXT_TINT_VALUE] = {L"Value", L"Değere"},
    [TEXT_COLOR_NORMAL] = {L"Normal", L"Normal"},
    [TEXT_COLOR_GOOD] = {L"High battery", L"Yüksek pil"},
    [TEXT_COLOR_MEDIUM] = {L"Medium battery", L"Orta pil"},
    [TEXT_COLOR_LOW] = {L"Low battery", L"Düşük pil"},
    [TEXT_COLOR_CHARGING] = {L"Charging", L"Şarj olurken"},
    [TEXT_COLOR_BACKGROUND] = {L"Background", L"Arka plan"},
    [TEXT_AUTOMATIC_COLOR] = {L"Automatic", L"Otomatik"},
    [TEXT_LOW_LEVEL] = {L"Low battery starts at", L"Düşük pil sınırı"},
    [TEXT_MEDIUM_LEVEL] = {L"Medium battery starts at", L"Orta pil sınırı"},
    [TEXT_DEVICES] = {L"Devices", L"Cihazlar"},
    [TEXT_DEVICE_NAME] = {L"Name", L"Ad"},
    [TEXT_DEVICE_KIND] = {L"Icon", L"Simge"},
    [TEXT_DEVICE_ORDER] = {L"Order on the taskbar", L"Görev çubuğundaki sıra"},
    [TEXT_MOVE_UP] = {L"Move up", L"Yukarı"},
    [TEXT_MOVE_DOWN] = {L"Move down", L"Aşağı"},
    [TEXT_OTHER] = {L"Other", L"Diğer"},
    [TEXT_ALERT_FULL] = {L"Tell me when charging is complete", L"Şarj dolunca bildir"},
    [TEXT_FULL_BATTERY] = {L"Fully charged", L"Şarj doldu"},
    [TEXT_LANGUAGE] = {L"Language", L"Dil"},
    [TEXT_LANGUAGE_AUTOMATIC] = {L"Automatic", L"Otomatik"},
    [TEXT_LANGUAGE_TURKISH] = {L"Türkçe", L"Türkçe"},
    [TEXT_LANGUAGE_ENGLISH] = {L"English", L"English"},
    [TEXT_CREATE] = {L"Create", L"Oluştur"},
    [TEXT_DEFAULTS] = {L"Restore default appearance", L"Varsayılan görünüme dön"},
    [TEXT_RESET] = {L"Reset", L"Sıfırla"},
    [TEXT_RESET_QUESTION] = {L"Reset the appearance, device names and hidden devices?", L"Görünüm, cihaz adları ve gizlenen cihazlar sıfırlansın mı?"},
    [TEXT_REPORT] = {L"Diagnostic report", L"Tanılama raporu"},
};

static DWORD language;

void set_language(DWORD choice)
{
    language = choice;
}

const wchar_t *text(TextId id)
{
    BOOL turkish = language == LANGUAGE_AUTOMATIC
                       ? PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_TURKISH
                       : language == LANGUAGE_TURKISH;

    return strings[id][turkish];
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
