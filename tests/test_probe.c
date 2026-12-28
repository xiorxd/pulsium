#include "probes.h"

#include <stdio.h>
#include <string.h>

static int failures;

static int from_hex(const char *text, uint8_t *out)
{
    unsigned value;
    int count = 0, used;

    while (sscanf(text, "%2x%n", &value, &used) == 1) {
        out[count++] = (uint8_t)value;
        text += used;
    }
    return count;
}

static void expect(const Probe *probe, const char *reply, int length, Reply expected, int percent,
                   bool charging, int line)
{
    uint8_t bytes[128] = {0};
    Reading reading = {-1, false, 0};
    Reply result;

    from_hex(reply, bytes);
    result = probe_parse(probe, bytes, length, &reading);
    if (result != expected ||
        (expected == REPLY_VALID && (reading.percent != percent || reading.charging != charging))) {
        printf("line %d: result %d, %d%%, charging %d\n", line, result, reading.percent,
               reading.charging);
        failures++;
    }
}

static void expect_request(const Probe *probe, int length, const char *expected, int line)
{
    uint8_t request[PROBE_REPORT], bytes[PROBE_REPORT] = {0};
    int count = from_hex(expected, bytes);

    if (probe_request(probe, request) != length || memcmp(request, bytes, (size_t)count)) {
        printf("line %d: wrong request\n", line);
        failures++;
    }
    if (probe->transport == SEND_OUTPUT) {
        Reading reading = {-1, false, 0};
        if (probe_parse(probe, request, 64, &reading) == REPLY_VALID) {
            printf("line %d: accepts its own request\n", line);
            failures++;
        }
    }
}

#define VALID(probe, reply, length, percent, charging) \
    expect(&probe, reply, length, REPLY_VALID, percent, charging, __LINE__)
#define ASLEEP(probe, reply, length) expect(&probe, reply, length, REPLY_ASLEEP, 0, false, __LINE__)
#define IGNORED(probe, reply, length) expect(&probe, reply, length, REPLY_IGNORED, 0, false, __LINE__)
#define SENDS(probe, length, bytes) expect_request(&probe, length, bytes, __LINE__)

static void test_headsets(void)
{
    SENDS(arctis_nova_7, 2, "00 b0");
    VALID(arctis_nova_7, "b0 03 40 03", 64, 64, false);
    VALID(arctis_nova_7, "b0 03 40 01", 64, 64, true);
    VALID(arctis_nova_7, "00 b0 03 40 03", 65, 64, false);
    ASLEEP(arctis_nova_7, "b0 00 40 00", 64);
    VALID(arctis_nova_7_steps, "b0 03 03 03", 64, 75, false);
    ASLEEP(arctis_nova_5, "b0 02 00 50 00", 64);
    VALID(arctis_nova_5, "b0 03 00 50 01", 64, 80, true);
    VALID(arctis_nova_pro, "06 b0 00 00 00 00 04 00 00 00 00 00 00 00 00 08", 64, 50, false);
    VALID(gamebuds, "b0 00 00 02 03 00 37", 64, 55, false);
    VALID(corsair_void, "64 00 16 b1 01", 5, 22, false);
    VALID(corsair_void, "64 00 e4 b1 05", 5, 100, true);
    ASLEEP(corsair_void, "64 00 00 b1 00", 5);
    SENDS(corsair_headset, 4, "02 09 02 0f");
    VALID(corsair_headset, "01 01 02 00 ca 03", 64, 97, false);
    IGNORED(corsair_headset, "01 01 02 00 01 00", 64);
    SENDS(cloud_2, 4, "06 ff bb 02");
    VALID(cloud_2, "06 ff bb 02 00 0f 20 4b", 20, 75, false);
    SENDS(cloud_3, 2, "66 89");
    VALID(cloud_3, "66 89 0e d7 30", 62, 48, false);
    VALID(cloud_3, "66 0d 0e d7 30", 62, 48, false);
    VALID(cloud_3s, "0c 02 03 01 00 06 59", 64, 89, false);
    VALID(hyperx_universal, "51 02 2f 00 1c 00 e8 0e", 64, 47, false);
    VALID(cloud_alpha, "21 bb 0b 50", 31, 80, false);
    VALID(cloud_stinger_core, "ff 12 05 00 00 00 00 00 00 03 00 e3 0e", 64, 50, false);
    IGNORED(cloud_stinger_core, "ff 01 00", 64);
    SENDS(inzone_h5, 14, "02 0c 01 00 fc 08 96 c3 41 04 01 01 00 a0");
    VALID(inzone_h5, "02 0e 04 ff 0b 00 96 c3 14 04 10 02 01 00 32 b6", 64, 50, false);
    VALID(audeze_maxwell, "07 0c 00 05 5b 03 00 d6 0c 00 05 5d 05 00 d6 0c 00 00 43", 62, 67, false);
    VALID(logitech_g321, "27 2b 00 0b 01 02 03 04 05 06 01 01 01 00 29", 64, 41, false);
    VALID(jbl_quantum_simple, "49 55", 2, 85, false);
    VALID(jabra, "05 00 04 01 c8 12 02 01 3c", 64, 60, true);
}

static void test_mice(void)
{
    SENDS(steelseries_mouse, 2, "00 d2");
    VALID(steelseries_mouse, "d2 04", 64, 15, false);
    VALID(steelseries_mouse_cable, "92 95", 64, 100, true);
    IGNORED(steelseries_mouse, "40 ff 01", 64);
    SENDS(razer_1f, 90, "00 00 1f 00 00 00 02 07 80");
    VALID(razer_1f, "00 02 1f 00 00 00 02 07 80 00 ab", 91, 67, false);
    ASLEEP(razer_1f, "00 04 1f 00 00 00 02 07 80 00 00", 91);
    IGNORED(razer_1f, "00 01 1f 00 00 00 02 07 80 00 00", 91);
    VALID(razer_9f, "00 02 9f 00 00 00 02 07 80 00 c5", 91, 77, false);
    VALID(corsair_wireless, "01 02 00 26 02", 64, 55, false);
    VALID(corsair_cable, "00 00 02 00 26 02", 65, 55, false);
    SENDS(asus_mouse, 3, "00 12 07");
    VALID(asus_mouse, "00 12 07 00 00 35 02 14 fd 0e 00", 65, 53, false);
    VALID(asus_mouse_numbered, "03 12 07 00 00 35 02 14 fd 0e 00", 64, 53, false);
    IGNORED(asus_mouse, "00 ff aa", 65);
    SENDS(aurora_mouse, 7, "00 00 00 02 02 00 83");
    VALID(aurora_mouse, "00 a1 00 02 02 00 83 01 60", 65, 96, true);
    VALID(aurora_mouse, "00 a1 00 02 02 00 83 00 2b", 65, 43, false);
    IGNORED(aurora_mouse, "00 a4 00 02 02 00 83 00 2b", 65);
    VALID(vaxee_mouse, "0e a5 0b 01 01 0f", 64, 75, false);
    VALID(keychron_mouse, "b4 06 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 e3", 64, 99, true);
    VALID(attack_shark, "03 55 40 01 2a", 8, 42, false);
    VALID(attack_shark, "03 10 40 01 08", 8, 80, false);
    VALID(attack_shark, "03 10 40 03 07", 8, 70, true);
    IGNORED(attack_shark, "03 10 50 01 08", 8);
    VALID(rongyuan_keyboard, "00 00 4d 00 00 01 01 01", 65, 77, false);
    IGNORED(rongyuan_mouse, "00 00 4d 00 00 01 01 01", 65);
    VALID(rongyuan_mouse, "00 00 4d 31 00 00 01 03", 65, 49, false);
    VALID(ajazz_mouse, "05 00 00 46 01 00 01 02", 65, 70, false);
}

static void test_keyboards(void)
{
    SENDS(asus_keyboard, 3, "00 12 01");
    VALID(asus_keyboard, "12 01 00 00 00 47 04 01 00 0a 47 81", 64, 71, false);
    VALID(asus_keyboard, "12 01 00 00 00 44 04 01 01 0a 44 61", 64, 68, true);
    VALID(asus_falchion, "12 01 00 00 00 05 02 01 01 14 34 84 0f", 64, 52, true);
    SENDS(compx_keyboard, 20, "13 4a 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 5e");
    VALID(compx_keyboard, "13 4a 01 00 02 34 01", 20, 52, false);
    VALID(steelseries_apex, "00 12 13", 65, 90, false);
    SENDS(sonix_keyboard, 33, "00 20 01");
    VALID(sonix_keyboard, "00 20 01 00 29", 33, 41, false);
}

static void test_gamepads(void)
{
    uint8_t report[64] = {0x01};
    Reading reading;

    report[53] = 0x07;
    if (probe_parse(&dualsense, report, sizeof report, &reading) != REPLY_VALID || reading.percent != 75)
        failures += printf("DualSense\n");
    report[53] = 0x15;
    if (probe_parse(&dualsense, report, sizeof report, &reading) != REPLY_VALID ||
        reading.percent != 55 || !reading.charging)
        failures += printf("DualSense charging\n");
    VALID(switch_controller, "21 00 80", 49, 100, false);
    VALID(switch_controller, "30 00 50", 49, 50, true);
    VALID(eightbitdo_ultimate_2, "02 04 04 00 21 01 00 00 00 00 00 00 00 00 00 00 00 00 50", 64, 80,
          false);
    VALID(gamesir_nova, "01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ff", 64, -1, true);
}

int main(void)
{
    test_headsets();
    test_mice();
    test_keyboards();
    test_gamepads();
    puts(failures ? "FAILED" : "OK");
    return failures != 0;
}
