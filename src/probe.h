#ifndef PULSIUM_PROBE_H
#define PULSIUM_PROBE_H

#include "vendor.h"

#define PROBE_REPORT 96

typedef enum {
    SEND_OUTPUT,
    SEND_OUTPUT_POLL_INPUT,
    SEND_FEATURE,
    SEND_FEATURE_READ_INPUT,
    GET_FEATURE,
    GET_INPUT,
    LISTEN
} Transport;

typedef enum {
    SCALE_NONE,
    SCALE_PERCENT,
    SCALE_SEVEN_BITS,
    SCALE_BYTE,
    SCALE_TENTHS,
    SCALE_FIVES,
    SCALE_TENS,
    SCALE_QUARTERS,
    SCALE_EIGHTHS,
    SCALE_STEPS_OF_FIVE,
    SCALE_ARCTIS_9,
    SCALE_SONY,
    SCALE_NINTENDO,
    SCALE_MILLIVOLTS_BE,
    SCALE_MILLIVOLTS_LE,
    SCALE_MODEL_LE,
    SCALE_MODEL_BE
} Scale;

typedef enum {
    TEST_NONE,
    TEST_EQUAL,
    TEST_BITS,
    TEST_NONZERO,
    TEST_ONE_OR_TWO,
    TEST_FOUR_OR_MORE
} Test;

typedef struct {
    uint8_t offset;
    Test test;
    uint8_t value;
} Flag;

typedef struct {
    uint8_t offset;
    uint8_t value;
} ByteAt;

typedef struct Probe {
    Transport transport;
    Scale scale;
    uint8_t level;
    uint8_t request_length;
    uint8_t request[20];
    ByteAt trailer;
    uint8_t reply_id;
    uint8_t match_count;
    ByteAt match[6];
    bool search;
    Flag charging;
    Flag offline;
    uint16_t timeout_ms;
    const struct Probe *link;
    const struct Probe *charge;
    const struct Probe *identify;
    const struct Probe *alternative;
    const struct Probe *fallback;
} Probe;

int probe_request(const Probe *probe, uint8_t out[PROBE_REPORT]);
Reply probe_parse(const Probe *probe, const uint8_t *report, int length, Reading *reading);

#endif
