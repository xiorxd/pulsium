#ifndef PULSIUM_HID_H
#define PULSIUM_HID_H

#include "device.h"

#define HID_MAX_COLLECTIONS 128
#define HID_MAX_REPORT 600

typedef struct {
    wchar_t path[MAX_PATH];
    wchar_t interface_id[ID_CHARS];
    wchar_t device_id[ID_CHARS];
    wchar_t product[NAME_CHARS];
    WORD vendor_id;
    WORD product_id;
    WORD usage_page;
    WORD usage;
    WORD input_length;
    WORD output_length;
    WORD feature_length;
    BYTE output_id;
    BOOL bluetooth;
} HidCollection;

typedef struct {
    int count;
    HidCollection items[HID_MAX_COLLECTIONS];
} HidCollections;

typedef struct {
    HANDLE file;
    OVERLAPPED io;
    BOOL pending;
    WORD input_length;
    WORD output_length;
    WORD feature_length;
    BYTE buffer[HID_MAX_REPORT];
} HidPort;

typedef void (*HidTrace)(const wchar_t *line);

void hid_enumerate(HidCollections *collections);
void hid_read_product(HidCollection *collection);
void hid_set_trace(HidTrace trace);

BOOL hid_open(HidPort *port, const HidCollection *collection);
void hid_close(HidPort *port);
BOOL hid_write(HidPort *port, const BYTE *report, int length);
int hid_read(HidPort *const *ports, int count, BYTE report[HID_MAX_REPORT], int *remaining_ms);
BOOL hid_set_feature(HidPort *port, const BYTE *report, int length);
int hid_get_feature(HidPort *port, BYTE report_id, BYTE report[HID_MAX_REPORT]);
int hid_get_input(HidPort *port, BYTE report_id, BYTE report[HID_MAX_REPORT]);

void scan_logitech(DeviceList *list, const HidCollections *collections, int mode);
void scan_receivers(DeviceList *list, HidCollections *collections, int mode);

#endif
