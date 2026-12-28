#include "models.h"
#include "probes.h"

#define VENDOR_ATK 0x373B
#define VENDOR_VXE 0x3554
#define VENDOR_ATK_KEYBOARD 0x320F
#define VENDOR_MCHOSE 0x3837
#define VENDOR_MCHOSE_REALTEK 0x5253
#define VENDOR_MCHOSE_KEYBOARD 0x41E4
#define VENDOR_MCHOSE_G7 0xA8A5
#define VENDOR_MCHOSE_A5 0x2023
#define VENDOR_REALTEK 0x0BDA

#define PRODUCTS(...) (const WORD[]){__VA_ARGS__, 0}

#define NATIVE(vendor, product, page, use, output, id, feature, native, type, maker)               \
    {.vendor_id = vendor, .product_id = product, .usage_page = page, .usage = use,                 \
     .output_length = output, .output_id = id, .feature_length = feature, .protocol = native,      \
     .kind = type, .brand = maker}
#define PROBED(vendor, list, page, use, how, type, maker, ...)                                     \
    {.vendor_id = vendor, .products = list, .usage_page = page, .usage = use,                      \
     .protocol = PROTOCOL_PROBE, .probe = &how, .kind = type, .brand = maker, __VA_ARGS__}

static const Model models[] = {
    NATIVE(VENDOR_ATK, 0, 0xFF02, 2, 17, 0x08, 0, PROTOCOL_COMPX, KIND_MOUSE, L"ATK"),
    NATIVE(VENDOR_VXE, 0, 0xFF02, 2, 17, 0x08, 0, PROTOCOL_COMPX, KIND_MOUSE, L"VXE"),
    NATIVE(VENDOR_ATK, 0, 0xFF05, 1, 64, 0x08, 0, PROTOCOL_ATK_NORDIC54, KIND_MOUSE, L"ATK"),
    NATIVE(VENDOR_ATK, 0, 0xFF1C, 0x92, 64, 0x04, 0, PROTOCOL_ATK_KEYBOARD, KIND_KEYBOARD, L"ATK"),
    NATIVE(VENDOR_ATK_KEYBOARD, 0x5088, 0xFF1C, 0x92, 0, 0x04, 0, PROTOCOL_ATK_KEYBOARD, KIND_KEYBOARD, L"ATK"),
    NATIVE(VENDOR_ATK_KEYBOARD, 0x5055, 0xFF1C, 0x92, 0, 0x04, 0, PROTOCOL_ATK_KEYBOARD, KIND_KEYBOARD, L"ATK"),

    NATIVE(VENDOR_MCHOSE, 0, 0xFF01, 0, 0, 0x4D, 0, PROTOCOL_MCHOSE_V3, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE_REALTEK, 0, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE, 0, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE_KEYBOARD, 0x1102, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_REALTEK, 0x4762, 0xFF01, 0, 0, 0, 21, PROTOCOL_MCHOSE_FEATURE, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE, 0, 0xFF01, 0, 65, 0, 0, PROTOCOL_MCHOSE_G, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE_G7, 0x2255, 0xFF01, 0, 65, 0, 0, PROTOCOL_MCHOSE_G, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE_A5, 0, 0xFFFF, 0, 0, 0, 65, PROTOCOL_MCHOSE_A5, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE_A5, 0, 0xFF01, 0, 0, 0, 65, PROTOCOL_MCHOSE_A5, KIND_MOUSE, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE, 0, 0xFF80, 1, 0, 0x4D, 0, PROTOCOL_MCHOSE_KEYBOARD_V3, KIND_KEYBOARD, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE, 0x3033, 0x0001, 0, 65, 0, 0, PROTOCOL_MCHOSE_KEYBOARD_V2, KIND_KEYBOARD, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE, 0x201B, 0xFF02, 2, 20, 0x13, 0, PROTOCOL_MCHOSE_KEYBOARD, KIND_KEYBOARD, L"MCHOSE"),
    NATIVE(VENDOR_MCHOSE_KEYBOARD, 0, 0xFF02, 2, 20, 0x13, 0, PROTOCOL_MCHOSE_KEYBOARD, KIND_KEYBOARD, L"MCHOSE"),

    NATIVE(VENDOR_RAZER, 0x056E, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK_CABLE, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x0A4E, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK_CABLE, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x056B, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK_CABLE, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0, 0xFF14, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x0565, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_MEDIATEK, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x0555, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_AIROHA, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x053A, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_AIROHA, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x054E, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_YSTECH, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x0550, 0xFF00, 1, 64, 0x02, 0, PROTOCOL_RAZER_YSTECH, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x0552, 0xFF00, 1, 64, 0x01, 0, PROTOCOL_RAZER_MACRONIX, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x057D, 0xFF82, 1, 0, 0, 64, PROTOCOL_RAZER_FEATURE, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x057C, 0xFF82, 1, 0, 0, 64, PROTOCOL_RAZER_FEATURE, KIND_HEADSET, L"Razer"),
    NATIVE(VENDOR_RAZER, 0x0A5B, 0xFF82, 1, 0, 0, 64, PROTOCOL_RAZER_FEATURE, KIND_HEADSET, L"Razer"),

    PROBED(0x1038, PRODUCTS(0x12B3, 0x12B6, 0x12D5, 0x12D7), 0xFF43, 0x0202, arctis_1, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x1260, 0x12AD, 0x1252), 0xFF43, 0x0202, arctis_7, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x220E, 0x2212, 0x2216, 0x2236), 0xFFC0, 1, arctis_7_plus, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x12C2, 0x12C4), 0, 0, arctis_9, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x2232, 0x2253, 0x2269, 0x226D), 0xFFC0, 1, arctis_nova_5, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x2202, 0x2206, 0x220A, 0x223A, 0x227A, 0x22A4), 0xFFC0, 1, arctis_nova_7_steps, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x22A1, 0x227E, 0x2258, 0x229E, 0x22AD, 0x22A9, 0x22A5, 0x22A7, 0x2298), 0xFFC0, 1, arctis_nova_7, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x12E0, 0x12E5, 0x225D), 0, 0, arctis_nova_pro, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x2244, 0x2290), 0xFFC0, 0, arctis_nova_elite, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x230A, 0x2317), 0xFFC0, 1, gamebuds, KIND_HEADSET, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x1838, 0x1878, 0x1852, 0x185C, 0x1860, 0x1858, 0x1874, 0x1840, 0x1848), 0xFFC0, 1, steelseries_mouse, KIND_MOUSE, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x183A, 0x187A, 0x1854, 0x185E, 0x1862, 0x185A, 0x1876, 0x1842, 0x184A), 0xFFC0, 1, steelseries_mouse_cable, KIND_MOUSE, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x1890), 0xFFC0, 1, steelseries_mouse_gen2, KIND_MOUSE, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x1830, 0x1872, 0x1726), 0xFFC0, 0, steelseries_rival, KIND_MOUSE, L"SteelSeries"),
    PROBED(0x1038, PRODUCTS(0x1630), 0xFFC1, 1, steelseries_apex, KIND_KEYBOARD, L"SteelSeries"),

    PROBED(0x1B1C, PRODUCTS(0x0A55, 0x0A51, 0x1B27, 0x0A14, 0x0A16, 0x0A17, 0x0A1D, 0x0A1A, 0x1B2A, 0x1B23, 0x1B29, 0x0A52, 0x0A38, 0x0A4F, 0x0A2B, 0x0A75, 0x0A56), 0xFFC5, 1, corsair_void, KIND_HEADSET, L"Corsair", .names = NAMES_CORSAIR),
    PROBED(0x1B1C, PRODUCTS(0x0A6B, 0x0A3E, 0x0A40, 0x0A64, 0x2A08, 0x2A02, 0x0A97, 0x2A1A), 0xFF42, 0, corsair_headset, KIND_HEADSET, L"Corsair", .output_id = 0x02, .names = NAMES_CORSAIR),
    PROBED(0x1B1C, PRODUCTS(0x0A69, 0x0A3D, 0x0A62), 0xFF42, 0, corsair_headset_cable, KIND_HEADSET, L"Corsair", .output_id = 0x02, .names = NAMES_CORSAIR),
    PROBED(0x1B1C, PRODUCTS(0x1B7F, 0x1BDC, 0x2B00, 0x1BA6, 0x1B81, 0x1B65, 0x1B66, 0x1B94), 0xFF42, 1, corsair_wireless, KIND_MOUSE, L"Corsair", .names = NAMES_CORSAIR),
    PROBED(0x1B1C, PRODUCTS(0x1B62, 0x2B07), 0xFF42, 1, corsair_wireless, KIND_KEYBOARD, L"Corsair", .names = NAMES_CORSAIR),
    PROBED(0x1B1C, PRODUCTS(0x1B80, 0x1B4C, 0x2B32, 0x1B5E, 0x2B2E, 0x1B98, 0x1BD6, 0x1BF1, 0x2B08, 0x1BF2, 0x1BDB, 0x2B22, 0x1BB8, 0x1BB2, 0x1B6E, 0x1BAB, 0x1BB5, 0x1BB6, 0x1BD3, 0x2B02, 0x2B10, 0x2B11, 0x2B23, 0x2B04), 0xFF42, 1, corsair_cable, KIND_OTHER, L"Corsair", .quiet = TRUE, .names = NAMES_CORSAIR),

    PROBED(0x03F0, PRODUCTS(0x0696, 0x018B, 0x0D93), 0xFF90, 0x0303, cloud_2, KIND_HEADSET, L"HyperX"),
    PROBED(0x0951, PRODUCTS(0x1718), 0xFF13, 1, cloud_2_kingston, KIND_HEADSET, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x05B7, 0x0C9D, 0x0FCC, 0x0995, 0x0795), 0xFF13, 1, cloud_3, KIND_HEADSET, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x02CC, 0x06BE), 0, 0, cloud_3s, KIND_HEADSET, L"HyperX", .output_id = 0x0C),
    PROBED(0x03F0, PRODUCTS(0x08BE), 0xFF13, 0xFF00, hyperx_universal, KIND_HEADSET, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x098D), 0xFF43, 0x0202, cloud_alpha, KIND_HEADSET, L"HyperX"),
    PROBED(0x0951, PRODUCTS(0x16C4, 0x1723), 0, 0x0303, cloud_flight, KIND_HEADSET, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x0A93, 0x0A8E, 0x0B93), 0xFF00, 1, cloud_stinger_core, KIND_HEADSET, L"HyperX"),
    PROBED(0x0951, PRODUCTS(0x170B, 0x1713, 0x173F, 0x1740), 0xFF00, 1, cloud_stinger_core, KIND_HEADSET, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x028E, 0x048E), 0xFF00, 1, pulsefire_haste, KIND_MOUSE, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x0D97, 0x0F98), 0xFF00, 0, hyperx_universal, KIND_MOUSE, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x0BB8), 0xFF90, 0xFF00, hyperx_universal, KIND_MOUSE, L"HyperX"),
    PROBED(0x03F0, PRODUCTS(0x0AB8), 0xFF90, 0xFF00, hyperx_universal_cable, KIND_MOUSE, L"HyperX"),

    PROBED(VENDOR_RAZER, NULL, 0, 0, razer_1f, KIND_OTHER, L"Razer", .feature_length = 91, .quiet = TRUE),

    PROBED(0x0B05, PRODUCTS(0x1A72, 0x1A70, 0x1B0C, 0x1B0A, 0x197F, 0x197D, 0x1A1A, 0x1A18, 0x1A94, 0x1A92, 0x1A68, 0x1A66, 0x1979, 0x1977, 0x19F4, 0x1A8D, 0x1AF5, 0x1AF3, 0x1C5A, 0x1C57, 0x1C56, 0x1B16, 0x1B63, 0x1B67, 0x1C0C, 0x1D4C, 0x1A24, 0x1CD3, 0x1CD5), 0, 0, asus_mouse, KIND_MOUSE, L"ASUS", .output_length = 65, .names = NAMES_ASUS),
    PROBED(0x0B05, PRODUCTS(0x18E5, 0x18E3, 0x1960, 0x195E, 0x1A59, 0x1A57, 0x1908, 0x1906, 0x1949, 0x1947, 0x18A0), 0, 0, asus_mouse_steps, KIND_MOUSE, L"ASUS", .output_length = 65, .names = NAMES_ASUS),
    PROBED(0x0B05, PRODUCTS(0x1ACE, 0x1AD0), 0xFF01, 0, asus_mouse_numbered, KIND_MOUSE, L"ASUS", .output_id = 0x03, .slot = 1, .names = NAMES_ASUS),
    PROBED(0x0B05, PRODUCTS(0x1ACE), 0xFF00, 2, asus_keyboard_numbered, KIND_KEYBOARD, L"ASUS", .output_id = 0x02, .slot = 2, .names = NAMES_ASUS),
    PROBED(0x0B05, PRODUCTS(0x1A07, 0x1A83, 0x1B3F, 0x1CEF, 0x1C24, 0x1AAE, 0x1B78), 0xFF00, 1, asus_keyboard, KIND_KEYBOARD, L"ASUS", .names = NAMES_ASUS),
    PROBED(0x0B05, PRODUCTS(0x193E, 0x193C, 0x1B04), 0xFF00, 1, asus_falchion, KIND_KEYBOARD, L"ASUS", .names = NAMES_ASUS),

    PROBED(0x258A, PRODUCTS(0x2022, 0x2023, 0x2024, 0x2025, 0x2033, 0x2034, 0x2036), 0, 0, aurora_mouse, KIND_MOUSE, L"Glorious", .feature_length = 65, .names = NAMES_GLORIOUS),
    PROBED(0x373E, NULL, 0xFFFF, 0, aurora_mouse, KIND_MOUSE, L"LAMZU", .feature_length = 65),
    PROBED(0x37B0, PRODUCTS(0x0001, 0x0003), 0xFFFF, 0, aurora_shared, KIND_MOUSE, L"LAMZU", .feature_length = 65, .names = NAMES_LAMZU),
    PROBED(0x37B0, NULL, 0xFFFF, 0, aurora_mouse, KIND_MOUSE, L"LAMZU", .feature_length = 65, .names = NAMES_LAMZU),
    PROBED(0x36A7, NULL, 0xFFFF, 0, aurora_mouse, KIND_MOUSE, L"WLmouse", .feature_length = 65),
    PROBED(0x33E4, NULL, 0, 0, aurora_mouse, KIND_MOUSE, L"G-Wolves", .feature_length = 65, .quiet = TRUE),
    PROBED(0x3710, PRODUCTS(0x5602, 0x9604, 0x9605), 0xFF05, 1, vaxee_mouse, KIND_MOUSE, L"Pulsar", .feature_length = 64),
    PROBED(0x3057, NULL, 0xFF05, 0, vaxee_mouse, KIND_MOUSE, L"VAXEE", .feature_length = 64),
    PROBED(0x3434, PRODUCTS(0xD028, 0xD026, 0xD05A, 0xD027, 0xD024, 0xD048, 0xD049, 0xD050, 0xD051, 0xD052, 0xD053, 0xD054, 0xD055, 0xD056, 0xD060), 0xFFC1, 1, keychron_mouse, KIND_MOUSE, L"Keychron"),
    PROBED(0x2516, PRODUCTS(0x01B7, 0x0169, 0x0167), 0xFF0A, 0, cooler_master_mouse, KIND_MOUSE, L"Cooler Master"),
    PROBED(0x0DB0, PRODUCTS(0x9E22, 0x0D3C, 0x0D3B), 0, 0, msi_mouse, KIND_MOUSE, L"MSI", .output_length = 65),
    PROBED(0x1D57, PRODUCTS(0xFA60, 0xFA65, 0xFA41, 0x212C, 0xFA55, 0x2155, 0xFA71, 0x2126, 0x2015), 0x000A, 0, attack_shark, KIND_MOUSE, NULL, .quiet = TRUE),
    PROBED(0x1D57, PRODUCTS(0xFA61), 0x000A, 0, attack_shark_x6, KIND_MOUSE, NULL, .quiet = TRUE),
    PROBED(0x24AE, NULL, 0, 0, rapoo, KIND_MOUSE, L"Rapoo", .quiet = TRUE),
    PROBED(0x3151, PRODUCTS(0x402D, 0x5031), 0xFFFF, 2, ajazz_mouse, KIND_MOUSE, NULL, .feature_length = 65),
#define RONGYUAN(vendor)                                                                           \
    PROBED(vendor, NULL, 0xFFFF, 2, rongyuan_keyboard, KIND_KEYBOARD, NULL, .feature_length = 65,  \
           .slot = 1, .quiet = TRUE),                                                              \
    PROBED(vendor, NULL, 0xFFFF, 2, rongyuan_mouse, KIND_MOUSE, NULL, .feature_length = 65,        \
           .slot = 2, .quiet = TRUE)
    RONGYUAN(0x3151),
    RONGYUAN(0x25AA),
    RONGYUAN(0x342D),
    RONGYUAN(0x347A),
    RONGYUAN(0x374A),
    RONGYUAN(0x379A),
    RONGYUAN(0x38A9),
    RONGYUAN(0x38EE),
    RONGYUAN(0x391D),
    RONGYUAN(0x39AB),
    PROBED(0x0C45, PRODUCTS(0xFEFC), 0xFF80, 1, aula_keyboard, KIND_KEYBOARD, L"AULA", .output_length = 33),
    PROBED(0x0C45, PRODUCTS(0xFEFE), 0xFF60, 0x61, sonix_keyboard, KIND_KEYBOARD, NULL, .output_length = 33),
    PROBED(0, NULL, 0xFF02, 2, compx_keyboard, KIND_KEYBOARD, NULL, .output_length = 20, .output_id = 0x13),
    NATIVE(0, 0, 0xFF02, 2, 17, 0x08, 0, PROTOCOL_COMPX, KIND_MOUSE, NULL),

    PROBED(0x0ECB, PRODUCTS(0x218D, 0x218E, 0x21A7, 0x21A9, 0x2125, 0x2126, 0x213B, 0x213D, 0x219A, 0x219B, 0x2127, 0x2128, 0x213E, 0x2140), 0xFF12, 0, jbl_quantum, KIND_HEADSET, L"JBL"),
    PROBED(0x0ECB, PRODUCTS(0x206B, 0x2115, 0x205C, 0x2069), 0, 0, jbl_quantum_simple, KIND_HEADSET, L"JBL", .feature_length = 2),
    PROBED(0x3329, PRODUCTS(0x4B19, 0x4B18), 0xFF13, 1, audeze_maxwell, KIND_HEADSET, L"Audeze"),
    PROBED(0x054C, PRODUCTS(0x0EBF), 0xFF04, 0, inzone_h5, KIND_HEADSET, L"Sony"),
    PROBED(0x054C, PRODUCTS(0x0FA8), 0xFF04, 0, inzone_h9, KIND_HEADSET, L"Sony"),
    PROBED(0x046D, PRODUCTS(0x0B1C), 0xFF32, 0, astro_a50, KIND_HEADSET, L"Logitech"),
    PROBED(0x046D, PRODUCTS(0x0B39), 0xFF00, 0x0212, logitech_g321, KIND_HEADSET, L"Logitech"),
    PROBED(0x0B0E, PRODUCTS(0x24C7, 0x24C8, 0x24C9, 0x24CA, 0x2E50, 0x2E51, 0x2E56, 0x2E57), 0xFF00, 0, jabra, KIND_HEADSET, L"Jabra", .output_id = 0x05),

    PROBED(0x054C, PRODUCTS(0x0CE6, 0x0DF2), 1, 5, dualsense, KIND_GAMEPAD, L"Sony", .name = L"DualSense"),
    PROBED(0x054C, PRODUCTS(0x05C4, 0x09CC, 0x0BA0), 1, 5, dualshock, KIND_GAMEPAD, L"Sony", .name = L"DualShock 4"),
    PROBED(0x054C, PRODUCTS(0x0CE6, 0x0DF2), 1, 5, dualsense_over_bluetooth, KIND_GAMEPAD, L"Sony", .name = L"DualSense", .bluetooth = TRUE, .quiet = TRUE),
    PROBED(0x054C, PRODUCTS(0x05C4, 0x09CC), 1, 5, dualshock_over_bluetooth, KIND_GAMEPAD, L"Sony", .name = L"DualShock 4", .bluetooth = TRUE, .quiet = TRUE),
    PROBED(0x057E, PRODUCTS(0x2009, 0x2006, 0x2007), 1, 0, switch_controller, KIND_GAMEPAD, L"Nintendo", .bluetooth = TRUE, .quiet = TRUE),
    PROBED(0x2DC8, PRODUCTS(0x310B), 0xFF7A, 1, eightbitdo_ultimate_2, KIND_GAMEPAD, L"8BitDo"),
#define EIGHTBITDO PRODUCTS(0x6009, 0x6006, 0x6007, 0x3012, 0x3013, 0x202E, 0x202F, 0x301A, 0x301B, 0x310A, 0x3106)
    PROBED(0x2DC8, EIGHTBITDO, 1, 0, eightbitdo, KIND_GAMEPAD, L"8BitDo", .quiet = TRUE),
    PROBED(0x2DC8, EIGHTBITDO, 1, 0, eightbitdo, KIND_GAMEPAD, L"8BitDo", .bluetooth = TRUE, .quiet = TRUE),
    PROBED(0x3537, PRODUCTS(0x10C6, 0x10C5, 0x100B), 0xFFF0, 0x40, gamesir_g7_pro, KIND_GAMEPAD, L"GameSir"),
    PROBED(0x3537, PRODUCTS(0x1098, 0x1040), 0xFF7A, 0, gamesir_nova, KIND_GAMEPAD, L"GameSir"),
    PROBED(0x3537, PRODUCTS(0x10BD, 0x10BE, 0x1141, 0x105A), 0xFF7A, 0, gamesir_t3, KIND_GAMEPAD, L"GameSir"),
    PROBED(0x3537, PRODUCTS(0x10ED, 0x10EF, 0x10E8, 0x10E9), 0xFF7A, 0, gamesir_cyclone, KIND_GAMEPAD, L"GameSir"),
};

static BOOL has_product(const Model *model, WORD product_id)
{
    if (!model->products)
        return !model->product_id || model->product_id == product_id;
    for (const WORD *id = model->products; *id; id++)
        if (*id == product_id)
            return TRUE;
    return FALSE;
}

static BOOL accepts(const Model *m, const HidCollection *c)
{
    if (m->protocol != PROTOCOL_PROBE && !m->feature_length && c->feature_length && !m->output_id)
        return FALSE;
    return (!m->vendor_id || m->vendor_id == c->vendor_id) && has_product(m, c->product_id) &&
           (!m->usage_page || m->usage_page == c->usage_page) &&
           (!m->usage || m->usage == c->usage) &&
           (!m->output_length || m->output_length == c->output_length) &&
           (!m->output_id || m->output_id == c->output_id) &&
           c->feature_length >= m->feature_length && m->bluetooth == c->bluetooth;
}

const Model *next_model(const HidCollection *collection, const Model *previous)
{
    for (const Model *m = previous ? previous + 1 : models; m < models + ARRAYSIZE(models); m++)
        if (accepts(m, collection))
            return m;
    return NULL;
}
