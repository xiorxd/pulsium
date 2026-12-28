#ifndef PULSIUM_VENDOR_H
#define PULSIUM_VENDOR_H

#include <stdbool.h>
#include <stdint.h>

#define VENDOR_REPORT 65

typedef enum {
    PROTOCOL_COMPX,
    PROTOCOL_ATK_NORDIC54,
    PROTOCOL_ATK_KEYBOARD,
    PROTOCOL_MCHOSE_FEATURE,
    PROTOCOL_MCHOSE_G,
    PROTOCOL_MCHOSE_V3,
    PROTOCOL_MCHOSE_KEYBOARD_V3,
    PROTOCOL_MCHOSE_KEYBOARD_V2,
    PROTOCOL_MCHOSE_KEYBOARD,
    PROTOCOL_MCHOSE_A5,
    PROTOCOL_RAZER_MEDIATEK,
    PROTOCOL_RAZER_MEDIATEK_CABLE,
    PROTOCOL_RAZER_AIROHA,
    PROTOCOL_RAZER_YSTECH,
    PROTOCOL_RAZER_MACRONIX,
    PROTOCOL_RAZER_FEATURE,
    PROTOCOL_PROBE
} Protocol;

typedef enum {
    STEP_BATTERY,
    STEP_CHARGING,
    STEP_MODEL,
    STEP_REMOTE_ON,
    STEP_REMOTE_OFF
} Step;

typedef enum {
    REPLY_IGNORED,
    REPLY_VALID,
    REPLY_ASLEEP
} Reply;

typedef struct {
    int percent;
    bool charging;
    uint16_t model;
} Reading;

bool protocol_uses_feature(Protocol protocol);
bool protocol_has_step(Protocol protocol, Step step);
int build_request(Protocol protocol, Step step, uint8_t out[VENDOR_REPORT]);
Reply parse_reply(Protocol protocol, Step step, const uint8_t *report, int length, Reading *reading);

#endif
