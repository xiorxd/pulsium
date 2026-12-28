#ifndef PULSIUM_NAMES_H
#define PULSIUM_NAMES_H

#include <stdint.h>

typedef enum {
    NAMES_NONE,
    NAMES_COMPX,
    NAMES_NEARLINK,
    NAMES_MCHOSE,
    NAMES_LAMZU,
    NAMES_CORSAIR,
    NAMES_ASUS,
    NAMES_GLORIOUS,
    NAMES_COUNT
} NameTable;

const char *find_model_name(NameTable table, uint16_t id);

#endif
