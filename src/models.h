#ifndef PULSIUM_MODELS_H
#define PULSIUM_MODELS_H

#include "device.h"
#include "hid.h"
#include "names.h"
#include "probe.h"

#define VENDOR_RAZER 0x1532

typedef struct {
    WORD vendor_id;
    WORD product_id;
    const WORD *products;
    WORD usage_page;
    WORD usage;
    WORD output_length;
    BYTE output_id;
    WORD feature_length;
    Protocol protocol;
    const Probe *probe;
    DeviceKind kind;
    const wchar_t *brand;
    const wchar_t *name;
    NameTable names;
    BYTE slot;
    BOOL quiet;
    BOOL bluetooth;
} Model;

const Model *next_model(const HidCollection *collection, const Model *previous);

#endif
