#include "names.h"
#include "vendor.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                           \
    do {                                                           \
        if (!(condition)) {                                        \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            failures++;                                            \
        }                                                          \
    } while (0)

static int from_hex(const char *text, uint8_t out[VENDOR_REPORT])
{
    unsigned value;
    int count = 0, used;

    memset(out, 0, VENDOR_REPORT);
    while (sscanf(text, "%2x%n", &value, &used) == 1) {
        out[count++] = (uint8_t)value;
        text += used;
    }
    return count;
}

static void check_request(Protocol protocol, Step step, int length, const char *expected)
{
    uint8_t request[VENDOR_REPORT], bytes[VENDOR_REPORT];
    int count = from_hex(expected, bytes);

    CHECK(build_request(protocol, step, request) == length);
    if (memcmp(request, bytes, (size_t)count)) {
        printf("protocol %d step %d: expected %s\n", protocol, step, expected);
        failures++;
    }
}

static void check_reply(Protocol protocol, Step step, int length, const char *text, Reply expected,
                        int percent, bool charging)
{
    uint8_t bytes[VENDOR_REPORT];
    Reading reading = {-1, false, 0};

    from_hex(text, bytes);
    if (parse_reply(protocol, step, bytes, length, &reading) != expected ||
        (expected == REPLY_VALID &&
         (reading.charging != charging || (step == STEP_BATTERY && reading.percent != percent)))) {
        printf("protocol %d step %d: %s -> %d%%\n", protocol, step, text, reading.percent);
        failures++;
    }
}

static void check_echo(Protocol protocol, Step step)
{
    uint8_t request[VENDOR_REPORT];
    Reading reading = {-1, false, 0};
    int length = build_request(protocol, step, request);

    if (parse_reply(protocol, step, request, length, &reading) != REPLY_IGNORED) {
        printf("protocol %d step %d accepts its own request\n", protocol, step);
        failures++;
    }
}

static void test_atk(void)
{
    check_request(PROTOCOL_COMPX, STEP_BATTERY, 17,
                  "08 04 00 00 00 00 00 00 00 00 00 00 00 00 00 00 49");
    check_reply(PROTOCOL_COMPX, STEP_BATTERY, 17,
                "08 04 00 00 00 02 23 00 0e 94 00 00 00 00 00 00 82", REPLY_VALID, 35, false);
    check_reply(PROTOCOL_COMPX, STEP_BATTERY, 17,
                "08 04 00 00 00 02 24 00 0e 94 00 00 00 00 00 00 82", REPLY_IGNORED, 0, false);

    check_request(PROTOCOL_ATK_NORDIC54, STEP_BATTERY, 64, "08 7d 72 02 00 01 07 01 00");
    check_request(PROTOCOL_ATK_NORDIC54, STEP_CHARGING, 64, "08 85 72 02 00 01 0f 01 00");
    check_reply(PROTOCOL_ATK_NORDIC54, STEP_BATTERY, 64, "08 72 00 05 00 07 01 2d", REPLY_VALID, 45,
                false);
}

static void check_model(Protocol protocol, int length, const char *text, uint16_t model,
                        const char *name, NameTable table)
{
    uint8_t bytes[VENDOR_REPORT];
    Reading reading = {-1, false, 0};
    const char *found;

    from_hex(text, bytes);
    CHECK(parse_reply(protocol, STEP_MODEL, bytes, length, &reading) == REPLY_VALID);
    CHECK(reading.model == model);
    found = find_model_name(table, reading.model);
    CHECK(found && !strcmp(found, name));
}

static void test_models(void)
{
    check_request(PROTOCOL_COMPX, STEP_MODEL, 17,
                  "08 10 00 00 00 00 00 00 00 00 00 00 00 00 00 00 3d");
    check_model(PROTOCOL_COMPX, 17, "08 10 00 00 00 02 02 53 00 00 00 00 00 00 00 00 e6", 0x0253,
                "ATK A9 Plus NK", NAMES_COMPX);
    check_model(PROTOCOL_COMPX, 17, "08 10 00 00 00 03 02 25 2e 00 00 00 00 00 00 00 e5", 0x0225,
                "ATK F1 Pro Max", NAMES_COMPX);
    check_model(PROTOCOL_COMPX, 17, "08 10 00 00 00 03 57 1a e4 00 00 00 00 00 00 00 e5", 0x571A,
                "Pulsar X2N CrazyLight Mini", NAMES_COMPX);
    check_request(PROTOCOL_ATK_NORDIC54, STEP_MODEL, 64, "08 cb 72 08 00 01 4a 06 00");
    check_model(PROTOCOL_ATK_NORDIC54, 64, "08 72 00 3a 01 4a 06 00 02 09 00 00 00", 0x0209,
                "VXE R1 S NK", NAMES_NEARLINK);
    CHECK(!find_model_name(NAMES_COMPX, 0xFFFF));
    CHECK(!find_model_name(NAMES_NONE, 1));
}

static void test_keyboards(void)
{
    check_reply(PROTOCOL_ATK_KEYBOARD, STEP_BATTERY, 64, "04 11 00 1a 00 00 00 00 5a 00", REPLY_VALID,
                90, false);
    check_reply(PROTOCOL_ATK_KEYBOARD, STEP_BATTERY, 64, "04 11 00 1a 00 00 00 00 64 02", REPLY_VALID,
                100, true);
    check_reply(PROTOCOL_ATK_KEYBOARD, STEP_BATTERY, 64, "04 11 00 ff 00", REPLY_ASLEEP, 0, false);

    check_reply(PROTOCOL_MCHOSE_KEYBOARD, STEP_BATTERY, 20, "13 4a 01 00 02 34 01", REPLY_VALID, 52,
                false);
    check_request(PROTOCOL_MCHOSE_KEYBOARD_V2, STEP_BATTERY, 65, "00 55 05 00 38 38 00 00 00 00");
    check_reply(PROTOCOL_MCHOSE_KEYBOARD_V2, STEP_BATTERY, 65,
                "00 aa 05 00 38 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 "
                "00 00 00 00 00 00 00 00 00 00 00 00 00 c0",
                REPLY_IGNORED, 0, false);
    check_reply(PROTOCOL_MCHOSE_KEYBOARD_V2, STEP_BATTERY, 65,
                "00 aa 05 00 00 38 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 "
                "00 00 00 00 00 00 00 00 00 00 00 00 00 c0",
                REPLY_VALID, 64, true);
    check_reply(PROTOCOL_MCHOSE_KEYBOARD_V3, STEP_BATTERY, 64, "4d 01 03 02 04 09 00 00 01 48",
                REPLY_VALID, 72, true);
}

static void test_mchose_mice(void)
{
    check_request(PROTOCOL_MCHOSE_FEATURE, STEP_BATTERY, 65, "11 f9 ff ff ff ff");
    check_reply(PROTOCOL_MCHOSE_FEATURE, STEP_BATTERY, 65,
                "11 f9 ac ad 8f ff f9 fa fc fd f6 9e ff 62 ff", REPLY_VALID, 97, false);
    check_reply(PROTOCOL_MCHOSE_FEATURE, STEP_BATTERY, 65,
                "11 f9 ff ff ff ff ff ff ff ff ff ff ff ff", REPLY_IGNORED, 0, false);
    check_reply(PROTOCOL_MCHOSE_G, STEP_BATTERY, 65, "00 aa 30 a5 0b 0a 01 01 01 2e 00 00 00",
                REPLY_VALID, 46, false);
    check_reply(PROTOCOL_MCHOSE_G, STEP_BATTERY, 65, "00 aa 30 a5 3c 0a 01 01 01 2e 01 00 00",
                REPLY_VALID, 46, true);
    check_reply(PROTOCOL_MCHOSE_V3, STEP_BATTERY, 64,
                "4d 01 01 0e 00 09 00 00 37 38 14 10 01 00 00 00 00 00 01 00 50 00", REPLY_VALID, 80,
                false);
    check_reply(PROTOCOL_MCHOSE_A5, STEP_BATTERY, 65, "00 a1 00 02 02 00 83 01 3c", REPLY_VALID, 60,
                true);
}

static void test_razer(void)
{
    uint8_t request[VENDOR_REPORT];

    check_request(PROTOCOL_RAZER_AIROHA, STEP_REMOTE_ON, 64, "02 80 07 00 00 50 41 0e 00 02 e1 01");
    check_request(PROTOCOL_RAZER_AIROHA, STEP_REMOTE_OFF, 64, "02 80 07 00 00 50 41 0e 00 02 e1 00");
    check_request(PROTOCOL_RAZER_AIROHA, STEP_BATTERY, 64, "02 80 08 00 00 50 41 08 00 03 21 00");
    check_request(PROTOCOL_RAZER_AIROHA, STEP_CHARGING, 64, "02 80 08 00 00 50 41 08 00 03 2a 00");
    check_reply(PROTOCOL_RAZER_AIROHA, STEP_BATTERY, 64,
                "02 0e 50 49 08 ce 2d 83 03 00 04 00 21 01 01 4b", REPLY_VALID, 75, false);
    check_reply(PROTOCOL_RAZER_YSTECH, STEP_BATTERY, 64,
                "02 1b 50 49 01 c0 59 31 29 01 03 00 0e 84 00 50 49 08 fa b8 ce 17 01 04 00 21 01 01 "
                "26",
                REPLY_VALID, 38, false);
    check_reply(PROTOCOL_RAZER_AIROHA, STEP_BATTERY, 64, "02 0d 50 49 01 c0", REPLY_IGNORED, 0, false);

    check_request(PROTOCOL_RAZER_MEDIATEK, STEP_BATTERY, 64, "02 00 60 00 00 00 04 00 00 80 21");
    build_request(PROTOCOL_RAZER_MEDIATEK, STEP_BATTERY, request);
    CHECK(request[62] == (0x02 ^ 0x60 ^ 0x04 ^ 0x80 ^ 0x21));
    check_reply(PROTOCOL_RAZER_MEDIATEK, STEP_BATTERY, 64,
                "02 02 60 00 00 00 05 00 80 80 21 01 01 2d", REPLY_VALID, 45, false);
    check_reply(PROTOCOL_RAZER_MEDIATEK, STEP_CHARGING, 64,
                "02 02 60 00 00 00 05 00 80 80 2a 01 01 01", REPLY_VALID, 0, true);

    check_reply(PROTOCOL_RAZER_FEATURE, STEP_BATTERY, 64, "07 02 1f 00 00 00 02 07 80 00 5c",
                REPLY_VALID, 92, false);
    check_reply(PROTOCOL_RAZER_FEATURE, STEP_CHARGING, 64, "07 02 1f 00 00 00 02 07 84 00 01",
                REPLY_VALID, 0, true);
}

int main(void)
{
    test_atk();
    test_models();
    test_keyboards();
    test_mchose_mice();
    test_razer();
    for (int protocol = 0; protocol <= PROTOCOL_RAZER_FEATURE; protocol++)
        for (int step = STEP_BATTERY; step <= STEP_MODEL; step++)
            if (protocol_has_step(protocol, step))
                check_echo(protocol, step);
    puts(failures ? "FAILED" : "OK");
    return failures != 0;
}
