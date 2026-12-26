/* Transfer USB 4 x dual mono, 44.1 kHz. All callbacks are synchronous.
 * Buffers are borrowed for one USB packet only. One owner until reboot. */
#pragma once
#include <stdint.h>
enum { USB4_STATE, USB4_DETACH, USB4_ATTACH, USB4_LAYOUT, USB4_CONFIGURED };
enum { U4_HOST=1,U4_DISK=2,U4_POWER=4,U4_VBUS=8,U4_MIDI=16,U4_IN=32,U4_OUT=64 };
typedef struct {
    uint32_t version;
    void (*send)(uint8_t *packet,unsigned frames);
    int (*receive)(const uint8_t *packet,unsigned frames);
} usb4_client;
typedef int (*usb4_control)(int command,int value);
usb4_control op1_usb4_bind(const usb4_client *);
