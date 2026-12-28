#include "vendor.h"

#include <string.h>

#define RAZER_BATTERY 0x21
#define RAZER_CABLE 0x2A

bool protocol_uses_feature(Protocol protocol)
{
    return protocol == PROTOCOL_MCHOSE_FEATURE || protocol == PROTOCOL_MCHOSE_A5 ||
           protocol == PROTOCOL_RAZER_FEATURE;
}

bool protocol_has_step(Protocol protocol, Step step)
{
    switch (step) {
    case STEP_BATTERY:
        return true;
    case STEP_CHARGING:
        return protocol == PROTOCOL_ATK_NORDIC54 ||
               (protocol >= PROTOCOL_RAZER_MEDIATEK && protocol <= PROTOCOL_RAZER_FEATURE);
    case STEP_MODEL:
        return protocol == PROTOCOL_COMPX || protocol == PROTOCOL_ATK_NORDIC54;
    default:
        return protocol == PROTOCOL_RAZER_AIROHA || protocol == PROTOCOL_RAZER_YSTECH ||
               protocol == PROTOCOL_RAZER_MACRONIX;
    }
}

static uint8_t xor_range(const uint8_t *data, int first, int last)
{
    uint8_t result = 0;

    for (int i = first; i <= last; i++)
        result ^= data[i];
    return result;
}

static uint8_t sum_range(const uint8_t *data, int first, int last)
{
    uint8_t result = 0;

    for (int i = first; i <= last; i++)
        result = (uint8_t)(result + data[i]);
    return result;
}

static uint16_t crc16(const uint8_t *data, int length)
{
    uint16_t crc = 0;

    for (int i = 0; i < length; i++) {
        crc ^= (uint16_t)(data[i] << 8);
        for (int bit = 0; bit < 8; bit++)
            crc = (uint16_t)(crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1);
    }
    return crc;
}

static int copy_request(uint8_t *out, const uint8_t *bytes, int count, int length)
{
    memcpy(out, bytes, (size_t)count);
    return length;
}

#define REQUEST(length, ...)                                                          \
    copy_request(out, (const uint8_t[]){__VA_ARGS__}, sizeof((uint8_t[]){__VA_ARGS__}), length)

static int build_airoha(Protocol protocol, Step step, uint8_t *out)
{
    int header = protocol == PROTOCOL_RAZER_MACRONIX ? 3 : 5;
    uint8_t *frame = out + header;
    int length;

    frame[0] = 0x50;
    frame[1] = 0x41;
    frame[3] = protocol == PROTOCOL_RAZER_AIROHA ? 0 : 1;
    if (step == STEP_REMOTE_ON || step == STEP_REMOTE_OFF) {
        frame[2] = 0x0E;
        frame[4] = 0x02;
        frame[5] = 0xE1;
        frame[6] = step == STEP_REMOTE_ON;
        length = 7;
    } else {
        frame[2] = 0x08;
        frame[4] = 0x03;
        frame[5] = step == STEP_BATTERY ? RAZER_BATTERY : RAZER_CABLE;
        length = 8;
    }
    out[0] = protocol == PROTOCOL_RAZER_MACRONIX ? 0x01 : 0x02;
    out[1] = 0x80;
    out[2] = (uint8_t)length;
    if (protocol == PROTOCOL_RAZER_YSTECH) {
        uint16_t crc = crc16(out, 64);
        out[3] = (uint8_t)crc;
        out[4] = (uint8_t)(crc >> 8);
    }
    return 64;
}

int build_request(Protocol protocol, Step step, uint8_t out[VENDOR_REPORT])
{
    memset(out, 0, VENDOR_REPORT);

    switch (protocol) {
    case PROTOCOL_COMPX:
        if (step == STEP_MODEL) {
            out[16] = 0x3D;
            return REQUEST(17, 0x08, 0x10);
        }
        out[16] = 0x49;
        return REQUEST(17, 0x08, 0x04);
    case PROTOCOL_ATK_NORDIC54:
        if (step == STEP_MODEL) {
            REQUEST(0, 0x08, 0x00, 0x72, 0x08, 0x00, 0x01, 0x4A, 0x06);
            out[1] = sum_range(out, 2, 7);
            return 64;
        }
        REQUEST(0, 0x08, 0x00, 0x72, 0x02, 0x00, 0x01, 0x07, 0x01);
        if (step == STEP_CHARGING)
            out[6] = 0x0F;
        out[1] = sum_range(out, 2, 7);
        return 64;
    case PROTOCOL_ATK_KEYBOARD:
        return REQUEST(64, 0x04, 0x11, 0x00, 0x1A);
    case PROTOCOL_MCHOSE_FEATURE:
        memset(out, 0xFF, VENDOR_REPORT);
        return REQUEST(VENDOR_REPORT, 0x11, 0xF9);
    case PROTOCOL_MCHOSE_G:
        return REQUEST(65, 0x00, 0x55, 0x30, 0xA5, 0x0B, 0x2E, 0x01, 0x01, 0x01);
    case PROTOCOL_MCHOSE_V3:
        return REQUEST(9, 0x4D, 0x01, 0x01, 0x00, 0x00, 0x09, 0x00, 0x00, 0x08);
    case PROTOCOL_MCHOSE_KEYBOARD_V3:
        return REQUEST(9, 0x4D, 0x01, 0x03, 0x00, 0x04, 0x09, 0x00, 0x00, 0x0E);
    case PROTOCOL_MCHOSE_KEYBOARD_V2:
        return REQUEST(65, 0x00, 0x55, 0x05, 0x00, 0x38, 0x38);
    case PROTOCOL_MCHOSE_KEYBOARD:
        return REQUEST(20, 0x13, 0x4A, 0x01);
    case PROTOCOL_MCHOSE_A5:
        return REQUEST(65, 0x00, 0x00, 0x00, 0x02, 0x02, 0x00, 0x83);
    case PROTOCOL_RAZER_MEDIATEK:
    case PROTOCOL_RAZER_MEDIATEK_CABLE:
        out[0] = 0x02;
        out[2] = 0x60;
        out[6] = 0x04;
        out[9] = protocol == PROTOCOL_RAZER_MEDIATEK ? 0x80 : 0x00;
        out[10] = step == STEP_CHARGING ? RAZER_CABLE : RAZER_BATTERY;
        out[62] = xor_range(out, 0, 61);
        return 64;
    case PROTOCOL_RAZER_AIROHA:
    case PROTOCOL_RAZER_YSTECH:
    case PROTOCOL_RAZER_MACRONIX:
        return build_airoha(protocol, step, out);
    case PROTOCOL_RAZER_FEATURE:
        REQUEST(0, 0x07, 0x00, 0x1F, 0x00, 0x00, 0x00, 0x02, 0x07, 0x80);
        if (step == STEP_CHARGING)
            out[8] = 0x84;
        out[62] = xor_range(out, 3, 60);
        return 64;
    default:
        return 0;
    }
}

static Reply accept(Reading *reading, Step step, int level, int charge)
{
    if (step == STEP_CHARGING) {
        reading->charging = level != 0;
        return REPLY_VALID;
    }
    if (level > 100 || (!level && !charge))
        return REPLY_IGNORED;
    reading->percent = level;
    reading->charging = charge != 0;
    return REPLY_VALID;
}

static Reply parse_mchose_feature(const uint8_t *r, int length, Reading *reading)
{
    int vendor, level, charge;

    if (length < 13 || r[0] != 0x11 || r[1] != 0xF9)
        return REPLY_IGNORED;
    vendor = (r[2] ^ 0xFF) | (r[3] ^ 0xFF) << 8;
    level = r[11] ^ 0xFF;
    charge = r[12] ^ 0xFF;
    if (!vendor)
        return REPLY_IGNORED;
    reading->model = (uint16_t)((r[4] ^ 0xFF) | (r[5] ^ 0xFF) << 8);
    return accept(reading, STEP_BATTERY, level, charge);
}

static Reply accept_model(Reading *reading, uint8_t customer, uint8_t model)
{
    reading->model = (uint16_t)(customer << 8 | model);
    return reading->model ? REPLY_VALID : REPLY_IGNORED;
}

static Reply parse_airoha(Step step, const uint8_t *r, int length, Reading *reading)
{
    uint8_t command = step == STEP_BATTERY ? RAZER_BATTERY : RAZER_CABLE;

    for (int i = 0; i + 13 < length; i++) {
        const uint8_t *f = r + i;
        if (f[0] != 0x50 || f[1] != 0x49)
            continue;
        if (step == STEP_REMOTE_ON || step == STEP_REMOTE_OFF) {
            if (f[10] == 0x0E)
                return REPLY_VALID;
        } else if (f[2] == 0x08 && f[10] == command && f[11] == 0x01 && f[12]) {
            return accept(reading, step, f[13], 0);
        }
    }
    return REPLY_IGNORED;
}

Reply parse_reply(Protocol protocol, Step step, const uint8_t *r, int length, Reading *reading)
{
    switch (protocol) {
    case PROTOCOL_COMPX:
        if (step == STEP_MODEL)
            return length >= 17 && r[0] == 0x08 && r[1] == 0x10 && !r[2] && r[5] >= 2 &&
                           sum_range(r, 0, 16) == 0x55
                       ? accept_model(reading, r[6], r[7]) : REPLY_IGNORED;
        if (length < 17 || r[0] != 0x08 || r[1] != 0x04 || r[2] || r[5] < 2 ||
            sum_range(r, 0, 16) != 0x55)
            return REPLY_IGNORED;
        return accept(reading, step, r[6], r[7]);
    case PROTOCOL_ATK_NORDIC54:
        if (step == STEP_MODEL)
            return length >= 13 && r[0] == 0x08 && r[1] == 0x72 && r[5] == 0x4A && r[6] >= 6
                       ? accept_model(reading, r[8], r[9]) : REPLY_IGNORED;
        if (length < 8 || r[0] != 0x08 || r[1] != 0x72 ||
            r[5] != (step == STEP_CHARGING ? 0x0F : 0x07))
            return REPLY_IGNORED;
        return accept(reading, step, r[7], 0);
    case PROTOCOL_ATK_KEYBOARD:
        if (length < 10 || r[0] != 0x04 || r[1] != 0x11)
            return REPLY_IGNORED;
        if (r[3] == 0xFF)
            return REPLY_ASLEEP;
        return r[3] == 0x1A && r[9] <= 2 ? accept(reading, step, r[8], r[9]) : REPLY_IGNORED;
    case PROTOCOL_MCHOSE_FEATURE:
        return parse_mchose_feature(r, length, reading);
    case PROTOCOL_MCHOSE_G:
        if (length < 11 || r[1] != 0xAA || r[2] != 0x30)
            return REPLY_IGNORED;
        return accept(reading, step, r[9], r[10]);
    case PROTOCOL_MCHOSE_V3:
        if (length < 21 || r[0] != 0x4D || r[3] < 13 || r[4] != 0x00 || r[5] != 0x09)
            return REPLY_IGNORED;
        reading->model = (uint16_t)(r[10] | r[11] << 8);
        return r[18] ? accept(reading, step, r[20], r[19]) : REPLY_ASLEEP;
    case PROTOCOL_MCHOSE_KEYBOARD_V3:
        if (length < 10 || r[0] != 0x4D || r[3] != 2 || r[4] != 0x04 || r[5] != 0x09 || r[8] > 2)
            return REPLY_IGNORED;
        return accept(reading, step, r[9], r[8]);
    case PROTOCOL_MCHOSE_KEYBOARD_V2:
        if (length < 42 || r[1] != 0xAA || r[2] != 0x05 || r[5] != 0x38 || r[6] || r[7])
            return REPLY_IGNORED;
        return accept(reading, step, r[41] & 0x7F, r[41] >> 7);
    case PROTOCOL_MCHOSE_KEYBOARD:
        if (length < 7 || r[0] != 0x13 || r[1] != 0x4A)
            return REPLY_IGNORED;
        return accept(reading, step, r[5], 0);
    case PROTOCOL_MCHOSE_A5:
        if (length < 9 || r[1] != 0xA1 || r[5] || r[6] != 0x83)
            return REPLY_IGNORED;
        return accept(reading, step, r[8], r[7]);
    case PROTOCOL_RAZER_MEDIATEK:
    case PROTOCOL_RAZER_MEDIATEK_CABLE:
        if (length < 63 || r[0] != 0x02 || r[11] != 0x01 || !r[12] ||
            r[10] != (step == STEP_CHARGING ? RAZER_CABLE : RAZER_BATTERY))
            return REPLY_IGNORED;
        return accept(reading, step, r[13], 0);
    case PROTOCOL_RAZER_AIROHA:
    case PROTOCOL_RAZER_YSTECH:
    case PROTOCOL_RAZER_MACRONIX:
        return parse_airoha(step, r, length, reading);
    case PROTOCOL_RAZER_FEATURE:
        if (length < 63 || r[0] != 0x07 || r[1] == 0x00 || r[7] != 0x07 ||
            r[8] != (step == STEP_CHARGING ? 0x84 : 0x80))
            return REPLY_IGNORED;
        return accept(reading, step, r[10], 0);
    default:
        return REPLY_IGNORED;
    }
}
