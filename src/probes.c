#include "probes.h"

#include <stddef.h>

#define MATCH(...)                                                      \
    .match = {__VA_ARGS__},                                             \
    .match_count = sizeof((ByteAt[]){__VA_ARGS__}) / sizeof(ByteAt)
#define REQUEST(...)                                                    \
    .request = {__VA_ARGS__}, .request_length = sizeof((uint8_t[]){__VA_ARGS__})

const Probe arctis_1 = {
    REQUEST(0x06, 0x12), MATCH({0, 0x06}, {1, 0x12}), .level = 3, .scale = SCALE_PERCENT,
    .offline = {2, TEST_EQUAL, 1},
};
const Probe arctis_7 = {
    REQUEST(0x06, 0x18), MATCH({0, 0x06}, {1, 0x18}), .level = 2, .scale = SCALE_PERCENT,
};
const Probe arctis_7_plus = {
    REQUEST(0x00, 0xB0), MATCH({0, 0xB0}), .level = 2, .scale = SCALE_QUARTERS,
    .offline = {1, TEST_EQUAL, 1}, .charging = {3, TEST_EQUAL, 1},
};
const Probe arctis_9 = {
    REQUEST(0x00, 0x20), MATCH({0, 0xAA}), .level = 3, .scale = SCALE_ARCTIS_9,
    .offline = {1, TEST_EQUAL, 0}, .charging = {4, TEST_EQUAL, 1},
};
const Probe arctis_nova_5 = {
    REQUEST(0x00, 0xB0), MATCH({0, 0xB0}), .level = 3, .scale = SCALE_PERCENT,
    .offline = {1, TEST_EQUAL, 2}, .charging = {4, TEST_EQUAL, 1},
};
const Probe arctis_nova_7_steps = {
    REQUEST(0x00, 0xB0), MATCH({0, 0xB0}), .level = 2, .scale = SCALE_QUARTERS,
    .offline = {3, TEST_EQUAL, 0}, .charging = {3, TEST_ONE_OR_TWO},
};
const Probe arctis_nova_7 = {
    REQUEST(0x00, 0xB0), MATCH({0, 0xB0}), .level = 2, .scale = SCALE_PERCENT,
    .offline = {3, TEST_EQUAL, 0}, .charging = {3, TEST_ONE_OR_TWO},
};
const Probe arctis_nova_pro = {
    REQUEST(0x06, 0xB0), MATCH({0, 0x06}, {1, 0xB0}), .level = 6, .scale = SCALE_EIGHTHS,
    .offline = {15, TEST_EQUAL, 1}, .charging = {15, TEST_EQUAL, 2},
};
const Probe arctis_nova_elite = {
    REQUEST(0x01, 0xB0), MATCH({0, 0x01}, {1, 0xB0}), .level = 6, .scale = SCALE_PERCENT,
    .offline = {15, TEST_EQUAL, 1}, .charging = {15, TEST_EQUAL, 2},
};
static const Probe gamebuds_right = {
    MATCH({0, 0xB0}, {4, 0x03}), .level = 6, .scale = SCALE_PERCENT,
};
const Probe gamebuds = {
    REQUEST(0x00, 0xB0), MATCH({0, 0xB0}, {3, 0x03}), .level = 5, .scale = SCALE_PERCENT,
    .alternative = &gamebuds_right,
};
const Probe steelseries_mouse = {
    REQUEST(0x00, 0xD2), MATCH({0, 0xD2}), .level = 1, .scale = SCALE_STEPS_OF_FIVE,
    .charging = {1, TEST_BITS, 0x80},
};
const Probe steelseries_mouse_cable = {
    REQUEST(0x00, 0x92), MATCH({0, 0x92}), .level = 1, .scale = SCALE_STEPS_OF_FIVE,
    .charging = {1, TEST_BITS, 0x80},
};
const Probe steelseries_mouse_gen2 = {
    REQUEST(0x00, 0xD2), MATCH({0, 0xD2}), .level = 2, .scale = SCALE_PERCENT,
    .charging = {1, TEST_ONE_OR_TWO},
};
const Probe steelseries_rival = {
    REQUEST(0x00, 0xAA, 0x01), MATCH({0, 0xAA}), .level = 1, .scale = SCALE_PERCENT,
};
const Probe steelseries_apex = {
    .transport = GET_INPUT, MATCH({1, 0x12}), .level = 2, .scale = SCALE_STEPS_OF_FIVE,
    .charging = {2, TEST_BITS, 0x80},
};

const Probe corsair_void = {
    REQUEST(0xC9, 0x64), MATCH({0, 0x64}, {3, 0xB1}), .level = 2, .scale = SCALE_SEVEN_BITS,
    .offline = {4, TEST_EQUAL, 0}, .charging = {4, TEST_FOUR_OR_MORE},
};
static const Probe corsair_headset_charge = {
    REQUEST(0x02, 0x09, 0x02, 0x10), MATCH({0, 0x01}, {1, 0x01}, {2, 0x02}, {3, 0x00}, {5, 0x00}),
    .charging = {4, TEST_EQUAL, 1},
};
const Probe corsair_headset = {
    REQUEST(0x02, 0x09, 0x02, 0x0F), MATCH({0, 0x01}, {1, 0x01}, {2, 0x02}, {3, 0x00}),
    .level = 4, .scale = SCALE_TENTHS, .charge = &corsair_headset_charge,
};
static const Probe corsair_headset_cable_charge = {
    REQUEST(0x02, 0x08, 0x02, 0x10), MATCH({0, 0x01}, {2, 0x02}, {3, 0x00}, {5, 0x00}),
    .charging = {4, TEST_EQUAL, 1},
};
const Probe corsair_headset_cable = {
    REQUEST(0x02, 0x08, 0x02, 0x0F), MATCH({0, 0x01}, {2, 0x02}, {3, 0x00}), .level = 4,
    .scale = SCALE_TENTHS, .charge = &corsair_headset_cable_charge,
};
static const Probe corsair_wireless_charge = {
    REQUEST(0x00, 0x09, 0x02, 0x10), MATCH({0, 0x01}, {1, 0x02}, {2, 0x00}, {4, 0x00}),
    .charging = {3, TEST_EQUAL, 1},
};
static const Probe corsair_wireless_model = {
    REQUEST(0x00, 0x09, 0x02, 0x12), MATCH({0, 0x01}, {1, 0x02}, {2, 0x00}, {5, 0x00}), .level = 3,
    .scale = SCALE_MODEL_LE,
};
const Probe corsair_wireless = {
    REQUEST(0x00, 0x09, 0x02, 0x0F), MATCH({0, 0x01}, {1, 0x02}, {2, 0x00}), .level = 3,
    .scale = SCALE_TENTHS, .charge = &corsair_wireless_charge,
    .identify = &corsair_wireless_model,
};
static const Probe corsair_cable_charge = {
    REQUEST(0x00, 0x08, 0x02, 0x10), MATCH({0, 0x00}, {1, 0x02}, {2, 0x00}, {4, 0x00}),
    .charging = {3, TEST_EQUAL, 1},
};
const Probe corsair_cable = {
    REQUEST(0x00, 0x08, 0x02, 0x0F), MATCH({0, 0x00}, {1, 0x02}, {2, 0x00}), .level = 3,
    .scale = SCALE_TENTHS, .charge = &corsair_cable_charge,
};

static const Probe cloud_2_charge = {
    REQUEST(0x06, 0xFF, 0xBB, 0x03), MATCH({0, 0x06}, {1, 0xFF}, {2, 0xBB}, {3, 0x03}),
    .charging = {4, TEST_ONE_OR_TWO},
};
const Probe cloud_2 = {
    REQUEST(0x06, 0xFF, 0xBB, 0x02), MATCH({0, 0x06}, {1, 0xFF}, {2, 0xBB}, {3, 0x02}),
    .level = 7, .scale = SCALE_PERCENT, .charge = &cloud_2_charge,
};
static const Probe cloud_2_kingston_charge = {
    REQUEST(0x06, 0x00, 0x02, 0x00, 0x9A, 0x00, 0x00, 0x68, 0x4A, 0x8E, 0x0A, 0x00, 0x00, 0x00, 0xBB,
            0x03),
    MATCH({0, 0x0B}, {2, 0xBB}, {3, 0x03}), .charging = {4, TEST_ONE_OR_TWO},
};
const Probe cloud_2_kingston = {
    REQUEST(0x06, 0x00, 0x02, 0x00, 0x9A, 0x00, 0x00, 0x68, 0x4A, 0x8E, 0x0A, 0x00, 0x00, 0x00, 0xBB,
            0x02),
    MATCH({0, 0x0B}, {2, 0xBB}, {3, 0x02}), .level = 7, .scale = SCALE_PERCENT,
    .charge = &cloud_2_kingston_charge,
};
static const Probe cloud_3_charge_alternative = {
    MATCH({0, 0x66}, {1, 0x0C}), .charging = {2, TEST_ONE_OR_TWO},
};
static const Probe cloud_3_charge = {
    REQUEST(0x66, 0x8A), MATCH({0, 0x66}, {1, 0x8A}), .charging = {2, TEST_ONE_OR_TWO},
    .alternative = &cloud_3_charge_alternative,
};
static const Probe cloud_3_alternative = {
    MATCH({0, 0x66}, {1, 0x0D}), .level = 4, .scale = SCALE_PERCENT,
};
const Probe cloud_3 = {
    REQUEST(0x66, 0x89), MATCH({0, 0x66}, {1, 0x89}), .level = 4, .scale = SCALE_PERCENT,
    .charge = &cloud_3_charge, .alternative = &cloud_3_alternative,
};
static const Probe cloud_3s_charge = {
    REQUEST(0x0C, 0x02, 0x03, 0x01, 0x00, 0x48), MATCH({0, 0x0C}, {3, 0x01}, {5, 0x48}),
    .charging = {6, TEST_EQUAL, 1},
};
const Probe cloud_3s = {
    REQUEST(0x0C, 0x02, 0x03, 0x01, 0x00, 0x06), MATCH({0, 0x0C}, {3, 0x01}, {5, 0x06}),
    .level = 6, .scale = SCALE_PERCENT, .charge = &cloud_3s_charge,
};
static const Probe hyperx_link = {
    REQUEST(0x52, 0x01), MATCH({0, 0x53}, {1, 0x01}), .offline = {2, TEST_EQUAL, 0},
};
const Probe hyperx_universal = {
    REQUEST(0x50, 0x02), MATCH({0, 0x51}, {1, 0x02}), .level = 2, .scale = SCALE_PERCENT,
    .charging = {3, TEST_ONE_OR_TWO}, .link = &hyperx_link,
};
const Probe hyperx_universal_cable = {
    REQUEST(0x50, 0x02), MATCH({0, 0x51}, {1, 0x02}), .level = 2, .scale = SCALE_PERCENT,
    .charging = {3, TEST_ONE_OR_TWO},
};
static const Probe cloud_alpha_link = {
    REQUEST(0x21, 0xBB, 0x03), MATCH({0, 0x21}, {1, 0xBB}, {2, 0x03}),
    .offline = {3, TEST_EQUAL, 1},
};
static const Probe cloud_alpha_charge = {
    REQUEST(0x21, 0xBB, 0x0C), MATCH({0, 0x21}, {1, 0xBB}, {2, 0x0C}),
    .charging = {3, TEST_EQUAL, 1},
};
const Probe cloud_alpha = {
    REQUEST(0x21, 0xBB, 0x0B), MATCH({0, 0x21}, {1, 0xBB}, {2, 0x0B}), .level = 3,
    .scale = SCALE_PERCENT, .link = &cloud_alpha_link, .charge = &cloud_alpha_charge,
};
const Probe cloud_flight = {
    REQUEST(0x21, 0xFF, 0x05), .level = 3, .scale = SCALE_MILLIVOLTS_BE,
    .charging = {3, TEST_BITS, 0x10},
};
const Probe cloud_stinger_core = {
    .transport = SEND_FEATURE, .reply_id = 0xFF,
    REQUEST(0xFF, 0x07, 0x00, 0xFD, 0x04, 0x0C, 0xF1, 0x02, 0x01, 0x04, 0xF0, 0x0C),
    MATCH({0, 0xFF}, {1, 0x12}), .level = 11, .scale = SCALE_MILLIVOLTS_LE,
    .charging = {9, TEST_FOUR_OR_MORE},
};
const Probe pulsefire_haste = {
    REQUEST(0x00, 0x51), MATCH({0, 0x51}), .level = 4, .scale = SCALE_PERCENT,
    .charging = {5, TEST_ONE_OR_TWO},
};

#define RAZER_REQUEST(transaction, command, checksum)                                         \
    .transport = SEND_FEATURE,                                                                \
    REQUEST(0x00, 0x00, transaction, 0x00, 0x00, 0x00, 0x02, 0x07, command),                  \
    .trailer = {89, checksum}, MATCH({7, 0x07}, {8, command}), .offline = {1, TEST_EQUAL, 0x04}
#define RAZER_PROBES(name, transaction, next)                                                 \
    static const Probe name##_charge = {                                                      \
        RAZER_REQUEST(transaction, 0x84, 0x81), .charging = {10, TEST_NONZERO},               \
    };                                                                                        \
    const Probe name = {                                                                      \
        RAZER_REQUEST(transaction, 0x80, 0x85), .level = 10, .scale = SCALE_BYTE,             \
        .charge = &name##_charge, .fallback = next,                                           \
    }

RAZER_PROBES(razer_9f, 0x9F, NULL);
RAZER_PROBES(razer_ff, 0xFF, &razer_9f);
RAZER_PROBES(razer_3f, 0x3F, &razer_ff);
RAZER_PROBES(razer_1f, 0x1F, &razer_3f);

const Probe asus_mouse = {
    REQUEST(0x00, 0x12, 0x07), MATCH({0, 0x12}, {1, 0x07}), .level = 4, .scale = SCALE_PERCENT,
    .charging = {9, TEST_NONZERO},
};
const Probe asus_mouse_steps = {
    REQUEST(0x00, 0x12, 0x07), MATCH({0, 0x12}, {1, 0x07}), .level = 4, .scale = SCALE_QUARTERS,
    .charging = {9, TEST_NONZERO},
};
const Probe asus_mouse_numbered = {
    REQUEST(0x03, 0x12, 0x07), MATCH({0, 0x03}, {1, 0x12}, {2, 0x07}), .level = 5,
    .scale = SCALE_PERCENT, .charging = {10, TEST_NONZERO},
};
const Probe asus_keyboard = {
    REQUEST(0x00, 0x12, 0x01), MATCH({0, 0x12}, {1, 0x01}), .level = 5, .scale = SCALE_PERCENT,
    .charging = {8, TEST_EQUAL, 1},
};
const Probe asus_falchion = {
    REQUEST(0x00, 0x12, 0x01), MATCH({0, 0x12}, {1, 0x01}), .level = 10, .scale = SCALE_PERCENT,
    .charging = {8, TEST_EQUAL, 1},
};
const Probe asus_keyboard_numbered = {
    REQUEST(0x02, 0x12, 0x01), MATCH({0, 0x02}, {1, 0x12}, {2, 0x01}), .level = 6,
    .scale = SCALE_PERCENT, .charging = {9, TEST_EQUAL, 1},
};

static const Probe aurora_shared_model = {
    .transport = SEND_FEATURE, REQUEST(0x00, 0x00, 0x00, 0x01, 0x06, 0x00, 0x8B, 0x02),
    MATCH({1, 0xA1}, {6, 0x8B}, {9, 0x37}, {10, 0xB0}), .level = 11, .scale = SCALE_MODEL_BE,
};
const Probe aurora_shared = {
    .transport = SEND_FEATURE, REQUEST(0x00, 0x00, 0x00, 0x02, 0x02, 0x00, 0x83),
    MATCH({1, 0xA1}, {6, 0x83}), .level = 8, .scale = SCALE_PERCENT, .charging = {7, TEST_NONZERO},
    .identify = &aurora_shared_model,
};
const Probe aurora_mouse = {
    .transport = SEND_FEATURE, REQUEST(0x00, 0x00, 0x00, 0x02, 0x02, 0x00, 0x83),
    MATCH({1, 0xA1}, {6, 0x83}), .level = 8, .scale = SCALE_PERCENT, .charging = {7, TEST_NONZERO},
};
static const Probe vaxee_charge = {
    .transport = SEND_FEATURE, .reply_id = 0x0E, REQUEST(0x0E, 0xA5, 0x10, 0x01, 0x01),
    MATCH({0, 0x0E}, {2, 0x10}), .charging = {5, TEST_NONZERO},
};
const Probe vaxee_mouse = {
    .transport = SEND_FEATURE, .reply_id = 0x0E, REQUEST(0x0E, 0xA5, 0x0B, 0x01, 0x01),
    MATCH({0, 0x0E}, {2, 0x0B}), .level = 5, .scale = SCALE_FIVES, .charge = &vaxee_charge,
};
const Probe keychron_mouse = {
    .transport = SEND_FEATURE_READ_INPUT, REQUEST(0xB3, 0x06), MATCH({0, 0xB4}, {1, 0x06}),
    .level = 20, .scale = SCALE_SEVEN_BITS, .charging = {20, TEST_BITS, 0x80},
};
const Probe cooler_master_mouse = {
    REQUEST(0x00, 0x46, 0x81), MATCH({0, 0x47}, {1, 0x81}), .level = 10, .scale = SCALE_PERCENT,
    .charging = {11, TEST_NONZERO},
};
const Probe msi_mouse = {
    REQUEST(0x00, 0x0F, 0x20), MATCH({0, 0x0F}, {1, 0x20}), .level = 14, .scale = SCALE_SEVEN_BITS,
    .charging = {14, TEST_BITS, 0x80},
};
static const Probe attack_shark_percent = {
    MATCH({0, 0x03}, {2, 0x40}, {3, 0x01}), .level = 4, .scale = SCALE_PERCENT,
};
const Probe attack_shark = {
    .transport = LISTEN, .timeout_ms = 2500, MATCH({0, 0x03}, {1, 0x10}, {2, 0x40}), .level = 4,
    .scale = SCALE_TENS, .charging = {3, TEST_EQUAL, 3}, .alternative = &attack_shark_percent,
};
const Probe attack_shark_x6 = {
    .transport = LISTEN, .timeout_ms = 2500, MATCH({0, 0x03}, {1, 0x10}, {2, 0x40}), .level = 4,
    .scale = SCALE_TENS, .charging = {3, TEST_EQUAL, 3},
};
const Probe rapoo = {
    .transport = LISTEN, .timeout_ms = 2500, MATCH({0, 0x07}), .level = 8, .scale = SCALE_PERCENT,
    .charging = {7, TEST_BITS, 0x02},
};
static const Probe rongyuan_keyboard_shared = {
    MATCH({4, 0x00}, {7, 0x03}), .level = 2, .scale = SCALE_PERCENT,
};
const Probe rongyuan_keyboard = {
    .transport = SEND_FEATURE, REQUEST(0x00, 0xF7), MATCH({4, 0x00}, {7, 0x01}), .level = 2,
    .scale = SCALE_PERCENT, .alternative = &rongyuan_keyboard_shared,
};
static const Probe rongyuan_mouse_shared = {
    MATCH({5, 0x00}, {7, 0x03}), .level = 3, .scale = SCALE_PERCENT,
};
const Probe rongyuan_mouse = {
    .transport = SEND_FEATURE, REQUEST(0x00, 0xF7), MATCH({5, 0x00}, {7, 0x02}), .level = 3,
    .scale = SCALE_PERCENT, .alternative = &rongyuan_mouse_shared,
};
const Probe ajazz_mouse = {
    .transport = SEND_FEATURE, .reply_id = 0x05, REQUEST(0x00, 0xF7),
    MATCH({0, 0x05}, {1, 0x00}, {2, 0x00}), .level = 3, .scale = SCALE_PERCENT,
};
const Probe compx_keyboard = {
    REQUEST(0x13, 0x4A, 0x01), .trailer = {19, 0x5E}, MATCH({0, 0x13}, {1, 0x4A}), .level = 5,
    .scale = SCALE_PERCENT,
};
const Probe aula_keyboard = {
    REQUEST(0x00, 0xAA, 0x10), MATCH({0, 0x55}, {1, 0x10}), .level = 25, .scale = SCALE_PERCENT,
    .charging = {26, TEST_NONZERO},
};
const Probe sonix_keyboard = {
    REQUEST(0x00, 0x20, 0x01), .trailer = {32, 0x21}, MATCH({0, 0x20}, {1, 0x01}, {2, 0x00}),
    .level = 3, .scale = SCALE_PERCENT,
};

const Probe jbl_quantum = {
    .transport = SEND_FEATURE_READ_INPUT,
    REQUEST(0x88, 0x00, 0xDD, 0x01, 0x00, 0x01, 0x00, 0x02, 0x00, 0x0D, 0x00),
    MATCH({0, 0x86}, {2, 0xDD}, {3, 0x01}, {5, 0x01}, {11, 0x0D}), .level = 15,
    .scale = SCALE_SEVEN_BITS, .charging = {15, TEST_BITS, 0x80},
};
static const Probe jbl_quantum_link = {
    .transport = GET_FEATURE, .reply_id = 0x68, MATCH({0, 0x68}), .offline = {1, TEST_EQUAL, 0},
};
const Probe jbl_quantum_simple = {
    .transport = GET_FEATURE, .reply_id = 0x49, MATCH({0, 0x49}), .level = 1,
    .scale = SCALE_PERCENT, .link = &jbl_quantum_link,
};
const Probe audeze_maxwell = {
    .transport = SEND_OUTPUT_POLL_INPUT, .reply_id = 0x07,
    REQUEST(0x06, 0x07, 0x80, 0x05, 0x5A, 0x03, 0x00, 0xD6, 0x0C, 0x00), .search = true,
    MATCH({0, 0x05}, {1, 0x5D}, {4, 0xD6}, {5, 0x0C}), .level = 8, .scale = SCALE_PERCENT,
};
const Probe inzone_h5 = {
    REQUEST(0x02, 0x0C, 0x01, 0x00, 0xFC, 0x08, 0x96, 0xC3, 0x41, 0x04, 0x01, 0x01, 0x00, 0xA0),
    MATCH({0, 0x02}, {6, 0x96}, {7, 0xC3}, {8, 0x14}, {9, 0x04}), .level = 14,
    .scale = SCALE_PERCENT, .charging = {13, TEST_EQUAL, 1}, .offline = {14, TEST_EQUAL, 0xFF},
};
const Probe inzone_h9 = {
    REQUEST(0x02, 0x0C, 0x01, 0x00, 0xFC, 0x08, 0x96, 0xC3, 0x41, 0x06, 0x01, 0x01, 0x00, 0xA2),
    MATCH({0, 0x02}, {8, 0x14}, {9, 0x06}), .level = 15, .scale = SCALE_PERCENT,
    .charging = {14, TEST_EQUAL, 1},
};
const Probe astro_a50 = {
    REQUEST(0x02, 0x0C, 0x03, 0x00, 0x06, 0x0C), MATCH({0, 0x02}, {1, 0x0C}, {4, 0x06}), .level = 6,
    .scale = SCALE_PERCENT, .charging = {8, TEST_NONZERO},
};
const Probe logitech_g321 = {
    .transport = SEND_FEATURE_READ_INPUT, REQUEST(0x24, 0x2B), MATCH({0, 0x27}, {1, 0x2B}),
    .level = 14, .scale = SCALE_PERCENT,
};
const Probe jabra = {
    REQUEST(0x05, 0x04, 0x00, 0x01, 0x46, 0x12, 0x02), MATCH({0, 0x05}, {5, 0x12}, {6, 0x02}),
    .level = 8, .scale = SCALE_PERCENT, .charging = {7, TEST_BITS, 0x01},
};

const Probe dualsense = {
    .transport = LISTEN, .timeout_ms = 300, MATCH({0, 0x01}), .level = 53, .scale = SCALE_SONY,
    .charging = {53, TEST_BITS, 0x10},
};
const Probe dualsense_over_bluetooth = {
    .transport = LISTEN, .timeout_ms = 300, MATCH({0, 0x31}), .level = 54, .scale = SCALE_SONY,
    .charging = {54, TEST_BITS, 0x10},
};
const Probe dualshock = {
    .transport = LISTEN, .timeout_ms = 300, MATCH({0, 0x01}), .level = 30, .scale = SCALE_SONY,
    .charging = {30, TEST_BITS, 0x10},
};
const Probe dualshock_over_bluetooth = {
    .transport = LISTEN, .timeout_ms = 300, MATCH({0, 0x11}), .level = 32, .scale = SCALE_SONY,
    .charging = {32, TEST_BITS, 0x10},
};
static const Probe switch_full = {
    MATCH({0, 0x30}), .level = 2, .scale = SCALE_NINTENDO, .charging = {2, TEST_BITS, 0x10},
};
const Probe switch_controller = {
    REQUEST(0x01, 0x00, 0x00, 0x01, 0x40, 0x40, 0x00, 0x01, 0x40, 0x40, 0x02), MATCH({0, 0x21}),
    .level = 2, .scale = SCALE_NINTENDO, .charging = {2, TEST_BITS, 0x10},
    .alternative = &switch_full,
};
static const Probe eightbitdo_usb = {
    MATCH({0, 0x04}), .level = 14, .scale = SCALE_SEVEN_BITS, .charging = {14, TEST_BITS, 0x80},
};
const Probe eightbitdo = {
    .transport = LISTEN, .timeout_ms = 500, MATCH({0, 0x01}), .level = 14,
    .scale = SCALE_SEVEN_BITS, .charging = {14, TEST_BITS, 0x80}, .alternative = &eightbitdo_usb,
};
const Probe eightbitdo_ultimate_2 = {
    REQUEST(0x81, 0x04, 0x21, 0x01, 0x00, 0x00, 0x06),
    MATCH({0, 0x02}, {1, 0x04}, {2, 0x04}, {4, 0x21}, {5, 0x01}), .level = 18,
    .scale = SCALE_PERCENT,
};
const Probe gamesir_g7_pro = {
    REQUEST(0x0F, 0x0B), MATCH({0, 0x12}), .level = 36, .scale = SCALE_PERCENT,
    .charging = {35, TEST_EQUAL, 1},
};
const Probe gamesir_nova = {
    REQUEST(0x00, 0x01, 0x01), MATCH({0, 0x01}), .level = 18, .scale = SCALE_PERCENT,
    .charging = {18, TEST_EQUAL, 0xFF},
};
const Probe gamesir_t3 = {
    REQUEST(0x00, 0x01, 0x01), MATCH({0, 0x01}), .level = 18, .scale = SCALE_SEVEN_BITS,
    .charging = {18, TEST_BITS, 0x80},
};
const Probe gamesir_cyclone = {
    REQUEST(0x00, 0x20, 0x00, 0x04, 0x24), MATCH({0, 0x20}, {1, 0x00}, {2, 0x23}), .level = 21,
    .scale = SCALE_PERCENT, .charging = {22, TEST_EQUAL, 1},
};
