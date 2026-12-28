#include "probe.h"
#include "battery.h"

#include <string.h>

enum { LEVEL_INVALID = -1, LEVEL_UNKNOWN = -2 };

int probe_request(const Probe *probe, uint8_t out[PROBE_REPORT])
{
    int length = probe->request_length;

    memset(out, 0, PROBE_REPORT);
    memcpy(out, probe->request, sizeof probe->request);
    if (probe->trailer.offset) {
        out[probe->trailer.offset] = probe->trailer.value;
        if (length <= probe->trailer.offset)
            length = probe->trailer.offset + 1;
    }
    return length;
}

static bool test_flag(const Flag *flag, const uint8_t *r, int length)
{
    uint8_t value;

    if (flag->test == TEST_NONE || flag->offset >= length)
        return false;
    value = r[flag->offset];
    switch (flag->test) {
    case TEST_EQUAL:
        return value == flag->value;
    case TEST_BITS:
        return value & flag->value;
    case TEST_NONZERO:
        return value != 0;
    case TEST_ONE_OR_TWO:
        return value == 1 || value == 2;
    case TEST_FOUR_OR_MORE:
        return value >= 4;
    default:
        return false;
    }
}

static int in_range(int value, int low, int high)
{
    return value < low || value > high ? LEVEL_INVALID : value;
}

static int from_millivolts(int millivolts)
{
    return millivolts < 2500 || millivolts > 4500 ? LEVEL_INVALID : percent_from_millivolts(millivolts);
}

static int read_level(const Probe *probe, const uint8_t *r, int length)
{
    int offset = probe->level;
    int value, next, wide;

    if (offset >= length)
        return LEVEL_INVALID;
    value = r[offset];
    next = offset + 1 < length ? r[offset + 1] : 0;

    switch (probe->scale) {
    case SCALE_PERCENT:
        return value == 0xFF ? LEVEL_UNKNOWN : in_range(value, 0, 100);
    case SCALE_SEVEN_BITS:
        return in_range(value & 0x7F, 0, 100);
    case SCALE_BYTE:
        return (value * 100 + 127) / 255;
    case SCALE_TENTHS:
        wide = in_range(value | next << 8, 10, 1000);
        return wide < 0 ? wide : wide / 10;
    case SCALE_FIVES:
        return in_range(value, 0, 20) < 0 ? LEVEL_INVALID : value * 5;
    case SCALE_TENS:
        return in_range(value, 0, 10) < 0 ? LEVEL_INVALID : value * 10;
    case SCALE_QUARTERS:
        return in_range(value, 0, 4) < 0 ? LEVEL_INVALID : value * 25;
    case SCALE_EIGHTHS:
        return in_range(value, 0, 8) < 0 ? LEVEL_INVALID : value * 100 / 8;
    case SCALE_STEPS_OF_FIVE:
        value &= 0x7F;
        if (value == 0x7F)
            return 100;
        return in_range(value, 1, 21) < 0 ? LEVEL_INVALID : value == 1 ? 1 : (value - 1) * 5;
    case SCALE_ARCTIS_9:
        value = (value - 0x68) * 100 / (0x9D - 0x68);
        return value < 1 ? 1 : value > 100 ? 100 : value;
    case SCALE_SONY:
        value = (value & 0x0F) * 10 + 5;
        return value > 100 ? 100 : value;
    case SCALE_NINTENDO:
        value = in_range(value >> 5, 0, 4);
        return value < 0 ? value : value ? value * 25 : 5;
    case SCALE_MILLIVOLTS_BE:
        return from_millivolts(value << 8 | next);
    case SCALE_MILLIVOLTS_LE:
        return from_millivolts(value | next << 8);
    default:
        return LEVEL_UNKNOWN;
    }
}

static bool matches(const Probe *probe, const uint8_t *r, int length)
{
    for (int i = 0; i < probe->match_count; i++)
        if (probe->match[i].offset >= length || r[probe->match[i].offset] != probe->match[i].value)
            return false;
    return true;
}

static Reply interpret(const Probe *probe, const uint8_t *r, int length, Reading *reading)
{
    int level;

    if (test_flag(&probe->offline, r, length))
        return REPLY_ASLEEP;
    reading->charging = test_flag(&probe->charging, r, length);
    if (probe->scale == SCALE_NONE)
        return REPLY_VALID;
    if (probe->scale == SCALE_MODEL_LE || probe->scale == SCALE_MODEL_BE) {
        if (probe->level + 1 >= length)
            return REPLY_IGNORED;
        reading->model = probe->scale == SCALE_MODEL_LE
                             ? (uint16_t)(r[probe->level] | r[probe->level + 1] << 8)
                             : (uint16_t)(r[probe->level] << 8 | r[probe->level + 1]);
        return reading->model ? REPLY_VALID : REPLY_IGNORED;
    }
    level = read_level(probe, r, length);
    if (level == LEVEL_INVALID || (level <= 0 && !reading->charging))
        return REPLY_IGNORED;
    reading->percent = level == LEVEL_UNKNOWN ? -1 : level;
    return REPLY_VALID;
}

Reply probe_parse(const Probe *probe, const uint8_t *report, int length, Reading *reading)
{
    bool unnumbered = probe->transport == SEND_OUTPUT || probe->transport == LISTEN;

    if (unnumbered && length > 1 && !report[0]) {
        report++;
        length--;
    }
    for (const Probe *p = probe; p; p = p->alternative) {
        int last = p->search ? length - 1 : 0;
        for (int start = 0; start <= last; start++) {
            Reply reply;
            if (!matches(p, report + start, length - start))
                continue;
            reply = interpret(p, report + start, length - start, reading);
            if (reply != REPLY_IGNORED)
                return reply;
        }
    }
    return REPLY_IGNORED;
}
