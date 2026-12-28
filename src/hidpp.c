#include "hidpp.h"
#include "battery.h"

#include <string.h>

#define SOFTWARE_ID 0x0B
#define REPLY_TIMEOUT_MS 400

#define FEATURE_ROOT 0x0000
#define FEATURE_NAME 0x0005
#define FEATURE_BATTERY_STATUS 0x1000
#define FEATURE_BATTERY_VOLTAGE 0x1001
#define FEATURE_UNIFIED_BATTERY 0x1004
#define FEATURE_ADC_MEASUREMENT 0x1F20

#define REGISTER_GET 0x81
#define REGISTER_GET_LONG 0x83
#define REGISTER_BATTERY_STATUS 0x07
#define REGISTER_BATTERY_CHARGE 0x0D
#define REGISTER_PAIRING 0xB5

#define ERROR_REPORT_V1 0x8F
#define ERROR_REPORT_V2 0xFF

enum {
    V1_INVALID_SUBID = 0x01,
    V1_CONNECT_FAIL = 0x04,
    V1_RESOURCE_ERROR = 0x09
};

enum { REPLY_OK = 0, REPLY_TIMEOUT = -1, REPLY_FEATURE_ERROR = -2 };

static int exchange(const HidppTransport *t, uint8_t device, uint8_t index, uint8_t call,
                    const uint8_t params[3], uint8_t reply[16])
{
    uint8_t out[HIDPP_LONG_LEN] = {0};
    uint8_t in[HIDPP_LONG_LEN];
    int remaining = REPLY_TIMEOUT_MS;

    out[0] = t->use_short ? HIDPP_SHORT_ID : HIDPP_LONG_ID;
    out[1] = device;
    out[2] = index;
    out[3] = call;
    memcpy(out + 4, params, 3);

    if (!t->send(t->ctx, out, t->use_short ? HIDPP_SHORT_LEN : HIDPP_LONG_LEN))
        return REPLY_TIMEOUT;

    while (remaining > 0) {
        memset(in, 0, sizeof in);
        if (t->receive(t->ctx, in, &remaining) < HIDPP_SHORT_LEN)
            return REPLY_TIMEOUT;
        if ((in[0] != HIDPP_SHORT_ID && in[0] != HIDPP_LONG_ID) || in[1] != device)
            continue;
        if (in[2] == index && in[3] == call) {
            memcpy(reply, in + 4, 16);
            return REPLY_OK;
        }
        if (in[3] == index && in[4] == call) {
            if (in[2] == ERROR_REPORT_V1)
                return in[5] ? in[5] : REPLY_FEATURE_ERROR;
            if (in[2] == ERROR_REPORT_V2)
                return REPLY_FEATURE_ERROR;
        }
    }
    return REPLY_TIMEOUT;
}

static int request(const HidppTransport *t, uint8_t device, uint8_t index, uint8_t function,
                   const uint8_t params[3], uint8_t reply[16])
{
    return exchange(t, device, index, (uint8_t)(function << 4 | SOFTWARE_ID), params, reply);
}

HidppPresence hidpp_ping(const HidppTransport *t, uint8_t device)
{
    const uint8_t params[3] = {0, 0, 0x5A};
    uint8_t reply[16];
    int status = request(t, device, FEATURE_ROOT, 1, params, reply);

    if (status == REPLY_OK)
        return reply[0] >= 2 ? HIDPP_ONLINE : HIDPP_LEGACY;
    if (status == V1_INVALID_SUBID)
        return device == HIDPP_DIRECT ? HIDPP_RECEIVER : HIDPP_LEGACY;
    if (status == V1_CONNECT_FAIL || status == V1_RESOURCE_ERROR)
        return HIDPP_OFFLINE;
    return HIDPP_ABSENT;
}

static uint8_t find_feature(const HidppTransport *t, uint8_t device, uint16_t feature)
{
    const uint8_t params[3] = {(uint8_t)(feature >> 8), (uint8_t)feature, 0};
    uint8_t reply[16];

    return request(t, device, FEATURE_ROOT, 0, params, reply) == REPLY_OK ? reply[0] : 0;
}

static void load_identity(const HidppTransport *t, uint8_t device, char *name, int capacity,
                          uint8_t *type)
{
    uint8_t params[3] = {0};
    uint8_t reply[16];
    uint8_t index = find_feature(t, device, FEATURE_NAME);
    int length, position = 0;

    name[0] = '\0';
    if (!index || request(t, device, index, 0, params, reply) != REPLY_OK)
        return;

    length = reply[0] < capacity - 1 ? reply[0] : capacity - 1;
    while (position < length) {
        int chunk = length - position < 16 ? length - position : 16;
        params[0] = (uint8_t)position;
        if (request(t, device, index, 1, params, reply) != REPLY_OK)
            break;
        memcpy(name + position, reply, (size_t)chunk);
        position += chunk;
    }
    name[position] = '\0';

    params[0] = 0;
    *type = request(t, device, index, 2, params, reply) == REPLY_OK ? reply[0] : 0xFF;
}

bool hidpp_load_profile(const HidppTransport *t, uint8_t device, HidppProfile *profile)
{
    static const uint16_t features[] = {
        FEATURE_UNIFIED_BATTERY, FEATURE_BATTERY_STATUS, FEATURE_BATTERY_VOLTAGE,
        FEATURE_ADC_MEASUREMENT
    };

    memset(profile, 0, sizeof *profile);
    load_identity(t, device, profile->name, sizeof profile->name, &profile->type);

    for (unsigned i = 0; i < sizeof features / sizeof *features; i++) {
        uint8_t index = find_feature(t, device, features[i]);
        if (index) {
            profile->battery_feature = features[i];
            profile->battery_index = index;
            break;
        }
    }
    profile->ready = profile->name[0] && profile->battery_index;
    return profile->ready;
}

static int percent_from_level(uint8_t level)
{
    if (level & 8) return 90;
    if (level & 4) return 50;
    if (level & 2) return 20;
    if (level & 1) return 5;
    return -1;
}

bool hidpp_read_battery(const HidppTransport *t, uint8_t device,
                        const HidppProfile *profile, HidppBattery *battery)
{
    const uint8_t params[3] = {0};
    uint8_t reply[16];
    uint8_t function = profile->battery_feature == FEATURE_UNIFIED_BATTERY ? 1 : 0;

    battery->percent = -1;
    battery->charging = false;
    battery->approximate = false;
    battery->offline = false;

    if (!profile->battery_index ||
        request(t, device, profile->battery_index, function, params, reply) != REPLY_OK)
        return false;

    switch (profile->battery_feature) {
    case FEATURE_UNIFIED_BATTERY:
        battery->percent = reply[0];
        battery->charging = reply[2] >= 1 && reply[2] <= 3;
        if (!reply[0]) {
            battery->percent = percent_from_level(reply[1]);
            battery->approximate = true;
        }
        break;
    case FEATURE_BATTERY_STATUS:
        battery->percent = reply[0] ? reply[0] : -1;
        battery->charging = reply[2] >= 1 && reply[2] <= 4;
        break;
    case FEATURE_BATTERY_VOLTAGE:
        battery->percent = percent_from_millivolts(reply[0] << 8 | reply[1]);
        battery->charging = (reply[2] & 0x80) && (reply[2] & 0x07) <= 1;
        battery->approximate = true;
        break;
    case FEATURE_ADC_MEASUREMENT:
        battery->offline = !(reply[2] & 0x01);
        battery->percent = percent_from_millivolts(reply[0] << 8 | reply[1]);
        battery->charging = reply[2] & 0x02;
        battery->approximate = true;
        break;
    }
    if (battery->percent > 100)
        battery->percent = 100;
    return true;
}

bool hidpp_read_legacy_battery(const HidppTransport *t, uint8_t device, HidppBattery *battery)
{
    const uint8_t params[3] = {0};
    uint8_t reply[16];

    memset(battery, 0, sizeof *battery);
    if (exchange(t, device, REGISTER_GET, REGISTER_BATTERY_CHARGE, params, reply) == REPLY_OK) {
        battery->percent = reply[0] > 100 ? 100 : reply[0];
        battery->charging = (reply[2] & 0xF0) == 0x50;
        return true;
    }
    if (exchange(t, device, REGISTER_GET, REGISTER_BATTERY_STATUS, params, reply) == REPLY_OK) {
        battery->percent = reply[0] >= 7 ? 90 : reply[0] >= 5 ? 50 : reply[0] >= 3 ? 20 : 5;
        battery->charging = (reply[1] & 0xF0) == 0x20;
        battery->approximate = true;
        return reply[0] != 0;
    }
    return false;
}

bool hidpp_read_pairing(const HidppTransport *t, uint8_t device, HidppProfile *profile)
{
    uint8_t params[3] = {(uint8_t)(0x40 + device - 1)};
    uint8_t reply[16];
    int length;

    if (exchange(t, HIDPP_DIRECT, REGISTER_GET_LONG, REGISTER_PAIRING, params, reply) != REPLY_OK ||
        reply[0] != params[0])
        return false;
    length = reply[1] < 14 ? reply[1] : 14;
    memcpy(profile->name, reply + 2, (size_t)length);
    profile->name[length] = '\0';

    params[0] = (uint8_t)(0x20 + device - 1);
    profile->type = 0xFF;
    if (exchange(t, HIDPP_DIRECT, REGISTER_GET_LONG, REGISTER_PAIRING, params, reply) == REPLY_OK) {
        uint8_t kind = reply[7] & 0x0F;
        profile->type = kind == 1 ? 0 : kind == 2 ? 3 : 0xFF;
    }
    return length > 0;
}
