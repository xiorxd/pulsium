#include "hidpp.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t queue[8][HIDPP_LONG_LEN];
    int head, tail;
    int sends;
    uint16_t feature;
    uint8_t battery[3];
    uint8_t paired_error;
    bool receiver;
} FakeDevice;

static int failures;

#define CHECK(condition)                                                  \
    do {                                                                  \
        if (!(condition)) {                                               \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition);        \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static const char fake_name[] = "Wireless Mouse MX Master 3";

static void push(FakeDevice *fake, const uint8_t *report, int length)
{
    memset(fake->queue[fake->tail], 0, HIDPP_LONG_LEN);
    memcpy(fake->queue[fake->tail++ % 8], report, (size_t)length);
    fake->tail %= 8;
}

static bool fake_send(void *ctx, const uint8_t *r, int length)
{
    FakeDevice *fake = ctx;
    uint8_t function = r[3] >> 4;
    uint8_t reply[HIDPP_LONG_LEN] = {HIDPP_LONG_ID, r[1], r[2], r[3]};
    const uint8_t mouse_movement[HIDPP_LONG_LEN] = {0x20, 1, 2, 3};
    const uint8_t other_software[HIDPP_LONG_LEN] = {HIDPP_LONG_ID, r[1], r[2], (uint8_t)(function << 4 | 1), 99};

    CHECK(length == (r[0] == HIDPP_SHORT_ID ? HIDPP_SHORT_LEN : HIDPP_LONG_LEN));
    fake->sends++;
    push(fake, mouse_movement, HIDPP_LONG_LEN);
    push(fake, other_software, HIDPP_LONG_LEN);

    if ((r[1] == HIDPP_DIRECT && fake->receiver) || (r[1] != HIDPP_DIRECT && fake->paired_error)) {
        uint8_t code = r[1] == HIDPP_DIRECT ? 1 : fake->paired_error;
        const uint8_t error[HIDPP_SHORT_LEN] = {HIDPP_SHORT_ID, r[1], 0x8F, r[2], r[3], code, 0};
        push(fake, error, HIDPP_SHORT_LEN);
        return true;
    }
    if (r[2] == 0 && function == 1) {
        reply[4] = 4;
        reply[5] = 5;
        reply[6] = r[6];
    } else if (r[2] == 0) {
        uint16_t feature = (uint16_t)(r[4] << 8 | r[5]);
        reply[4] = feature == 0x0005 ? 3 : feature == fake->feature ? 6 : 0;
    } else if (r[2] == 3 && function == 0) {
        reply[4] = sizeof fake_name - 1;
    } else if (r[2] == 3 && function == 2) {
        reply[4] = 3;
    } else if (r[2] == 3) {
        strncpy((char *)reply + 4, fake_name + r[4], 16);
    } else if (r[2] == 6 && function == (fake->feature == 0x1004 ? 1 : 0)) {
        memcpy(reply + 4, fake->battery, 3);
    } else {
        const uint8_t error[HIDPP_LONG_LEN] = {HIDPP_LONG_ID, r[1], 0xFF, r[2], r[3], 7};
        push(fake, error, HIDPP_LONG_LEN);
        return true;
    }
    push(fake, reply, HIDPP_LONG_LEN);
    return true;
}

static int fake_receive(void *ctx, uint8_t report[HIDPP_LONG_LEN], int *remaining_ms)
{
    FakeDevice *fake = ctx;

    if (fake->head == fake->tail) {
        *remaining_ms = 0;
        return 0;
    }
    memcpy(report, fake->queue[fake->head], HIDPP_LONG_LEN);
    fake->head = (fake->head + 1) % 8;
    *remaining_ms -= 1;
    return report[0] == HIDPP_SHORT_ID ? HIDPP_SHORT_LEN : HIDPP_LONG_LEN;
}

static bool silent_send(void *ctx, const uint8_t *report, int length)
{
    (void)ctx;
    (void)report;
    (void)length;
    return true;
}

static HidppBattery read(uint16_t feature, uint8_t a, uint8_t b, uint8_t c, bool use_short)
{
    FakeDevice fake = {.feature = feature, .battery = {a, b, c}, .receiver = true};
    HidppTransport transport = {&fake, use_short, fake_send, fake_receive};
    HidppProfile profile;
    HidppBattery battery;

    CHECK(hidpp_ping(&transport, 1) == HIDPP_ONLINE);
    CHECK(hidpp_load_profile(&transport, 1, &profile));
    CHECK(!strcmp(profile.name, fake_name));
    CHECK(profile.type == 3);
    CHECK(profile.battery_feature == feature);
    CHECK(hidpp_read_battery(&transport, 1, &profile, &battery));
    return battery;
}

static void test_batteries(void)
{
    HidppBattery b = read(0x1004, 85, 8, 0, true);
    CHECK(b.percent == 85 && !b.charging && !b.approximate);
    b = read(0x1004, 40, 4, 1, false);
    CHECK(b.percent == 40 && b.charging);
    b = read(0x1004, 0, 2, 0, true);
    CHECK(b.percent == 20 && b.approximate);
    b = read(0x1004, 50, 4, 4, true);
    CHECK(!b.charging);
    b = read(0x1000, 70, 50, 0, true);
    CHECK(b.percent == 70 && !b.charging);
    b = read(0x1000, 0, 0, 1, true);
    CHECK(b.percent == -1 && b.charging);
    b = read(0x1000, 30, 20, 5, true);
    CHECK(!b.charging);
    b = read(0x1001, 3811 >> 8, 3811 & 0xFF, 0, true);
    CHECK(b.percent == 50 && !b.charging && b.approximate);
    b = read(0x1001, 4300 >> 8, 4300 & 0xFF, 0x81, true);
    CHECK(b.percent == 100 && b.charging);
    b = read(0x1001, 3200 >> 8, 3200 & 0xFF, 0, true);
    CHECK(b.percent == 0);
}

static void test_presence(void)
{
    FakeDevice fake = {.receiver = true, .paired_error = 9};
    HidppTransport transport = {&fake, true, fake_send, fake_receive};

    CHECK(hidpp_ping(&transport, HIDPP_DIRECT) == HIDPP_RECEIVER);
    CHECK(hidpp_ping(&transport, 1) == HIDPP_OFFLINE);
    fake.paired_error = 8;
    CHECK(hidpp_ping(&transport, 2) == HIDPP_ABSENT);
    fake.receiver = false;
    CHECK(hidpp_ping(&transport, HIDPP_DIRECT) == HIDPP_ONLINE);
    transport.send = silent_send;
    CHECK(hidpp_ping(&transport, 3) == HIDPP_ABSENT);
}

static void test_device_without_battery(void)
{
    FakeDevice fake = {.receiver = true};
    HidppTransport transport = {&fake, true, fake_send, fake_receive};
    HidppProfile profile;
    HidppBattery battery;

    CHECK(!hidpp_load_profile(&transport, 1, &profile));
    CHECK(!strcmp(profile.name, fake_name));
    CHECK(!hidpp_read_battery(&transport, 1, &profile, &battery));
    CHECK(battery.percent == -1);
}

static bool legacy_send(void *ctx, const uint8_t *r, int length)
{
    FakeDevice *fake = ctx;
    uint8_t reply[HIDPP_LONG_LEN] = {HIDPP_SHORT_ID, r[1], r[2], r[3]};

    (void)length;
    if (r[2] == 0x81 && r[3] == 0x0D) {
        reply[4] = 65;
        reply[6] = 0x50;
    } else if (r[2] == 0x83 && r[3] == 0xB5 && r[4] == 0x41) {
        const uint8_t name[] = {0x41, 4, 'M', '7', '0', '5'};
        reply[0] = HIDPP_LONG_ID;
        memcpy(reply + 4, name, sizeof name);
    } else if (r[2] == 0x83 && r[3] == 0xB5 && r[4] == 0x21) {
        reply[0] = HIDPP_LONG_ID;
        reply[4] = 0x21;
        reply[11] = 2;
    } else {
        reply[2] = 0x8F;
        reply[3] = r[2];
        reply[4] = r[3];
        reply[5] = 1;
    }
    push(fake, reply, HIDPP_LONG_LEN);
    return true;
}

static void test_legacy_device(void)
{
    FakeDevice fake = {0};
    HidppTransport transport = {&fake, true, legacy_send, fake_receive};
    HidppProfile profile = {0};
    HidppBattery battery;

    CHECK(hidpp_ping(&transport, 2) == HIDPP_LEGACY);
    CHECK(hidpp_read_pairing(&transport, 2, &profile));
    CHECK(!strcmp(profile.name, "M705") && profile.type == 3);
    CHECK(hidpp_read_legacy_battery(&transport, 2, &battery));
    CHECK(battery.percent == 65 && battery.charging);
}

static void test_headset(void)
{
    HidppBattery b = read(0x1F20, 3811 >> 8, 3811 & 0xFF, 0x03, false);

    CHECK(b.percent == 50 && b.charging && !b.offline);
    b = read(0x1F20, 3811 >> 8, 3811 & 0xFF, 0x00, false);
    CHECK(b.offline);
}

int main(void)
{
    test_legacy_device();
    test_headset();
    test_batteries();
    test_presence();
    test_device_without_battery();
    puts(failures ? "FAILED" : "OK");
    return failures != 0;
}
