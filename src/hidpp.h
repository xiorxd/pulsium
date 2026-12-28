#ifndef PULSIUM_HIDPP_H
#define PULSIUM_HIDPP_H

#include <stdbool.h>
#include <stdint.h>

#define HIDPP_SHORT_ID 0x10
#define HIDPP_LONG_ID 0x11
#define HIDPP_SHORT_LEN 7
#define HIDPP_LONG_LEN 20
#define HIDPP_DIRECT 0xFF
#define HIDPP_MAX_PAIRED 6

typedef struct {
    void *ctx;
    bool use_short;
    bool (*send)(void *ctx, const uint8_t *report, int length);
    int (*receive)(void *ctx, uint8_t report[HIDPP_LONG_LEN], int *remaining_ms);
} HidppTransport;

typedef enum {
    HIDPP_ABSENT,
    HIDPP_OFFLINE,
    HIDPP_LEGACY,
    HIDPP_ONLINE,
    HIDPP_RECEIVER
} HidppPresence;

typedef struct {
    bool ready;
    char name[64];
    uint8_t type;
    uint16_t battery_feature;
    uint8_t battery_index;
} HidppProfile;

typedef struct {
    int percent;
    bool charging;
    bool approximate;
    bool offline;
} HidppBattery;

HidppPresence hidpp_ping(const HidppTransport *t, uint8_t device);
bool hidpp_load_profile(const HidppTransport *t, uint8_t device, HidppProfile *profile);
bool hidpp_read_battery(const HidppTransport *t, uint8_t device,
                        const HidppProfile *profile, HidppBattery *battery);
bool hidpp_read_legacy_battery(const HidppTransport *t, uint8_t device, HidppBattery *battery);
bool hidpp_read_pairing(const HidppTransport *t, uint8_t device, HidppProfile *profile);

#endif
