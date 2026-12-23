// SPDX-License-Identifier: MIT
// The USB names (as Momentum's name.c, Electrotechnique): the device shows as "Momentum Felucca"
#include "usb_names.h"

#define MIDI_NAME {'M', 'o', 'm', 'e', 'n', 't', 'u', 'm', ' ', 'F', 'e', 'l', 'u', 'c', 'c', 'a'}
#define MIDI_NAME_LEN 16

#define MANUFACTURER_NAME {'E', 'l', 'e', 'c', 't', 'r', 'o', 't', 'e', 'c', 'h', 'n', 'i', 'q', 'u', 'e'}
#define MANUFACTURER_NAME_LEN 16

struct usb_string_descriptor_struct usb_string_product_name = {2 + MIDI_NAME_LEN * 2, 3, MIDI_NAME};

struct usb_string_descriptor_struct usb_string_manufacturer_name = {2 + MANUFACTURER_NAME_LEN * 2, 3, MANUFACTURER_NAME};
