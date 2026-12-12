#ifndef _USB_CONFIG_H
#define _USB_CONFIG_H

// EP0 + EP1（EP1 は HID として宣言するだけで、通信は feature report のみ）
#define ENDPOINTS 2

#define USB_PORT D
#define USB_PIN_DP 3
#define USB_PIN_DM 4
#define USB_PIN_DPU 5

#define RV003USB_OPTIMIZE_FLASH    1
#define RV003USB_EVENT_DEBUGGING   0
#define RV003USB_HANDLE_IN_REQUEST 1
#define RV003USB_OTHER_CONTROL     1
#define RV003USB_HANDLE_USER_DATA  1
#define RV003USB_HID_FEATURES      1

#ifndef __ASSEMBLER__

#include <tinyusb_hid.h>

#ifdef INSTANCE_DESCRIPTORS

// feature report の ID と長さ（ID 1 byte + payload 7 bytes）。Windows は ID とサイズの一致が必須。
#define AGENT_LED_REPORT_ID      0xaa
#define AGENT_LED_REPORT_PAYLOAD 7

static const uint8_t device_descriptor[] = {
	18, 1,
	0x10, 0x01,
	0x0, 0x0, 0x0,
	0x08,
	0x09, 0x12, // VID 0x1209 (pid.codes)
	0x03, 0xd0, // PID 0xD003（rv003usb デモと同じ。host/uia_led.py と合わせる）
	0x02, 0x00,
	1, 2, 3,
	1,
};

static const uint8_t special_hid_desc[] = {
	HID_USAGE_PAGE ( 0xff ),
	HID_USAGE      ( 0x00 ),
	HID_REPORT_SIZE ( 8 ),
	HID_COLLECTION ( HID_COLLECTION_LOGICAL ),
		HID_REPORT_COUNT   ( AGENT_LED_REPORT_PAYLOAD ),
		HID_REPORT_ID      ( AGENT_LED_REPORT_ID )
		HID_USAGE          ( 0x01 ),
		HID_FEATURE        ( HID_DATA | HID_VARIABLE | HID_ABSOLUTE ) ,
	HID_COLLECTION_END,
};

static const uint8_t config_descriptor[] = {
	9, 2,
	0x22, 0x00,
	0x01, 0x01, 0x00,
	0x80,
	0x64,

	9, 4,
	0, 0,
	1,
	0x03,
	0x00,
	0xff,
	0,

	9, 0x21,
	0x10, 0x01,
	0x00,
	0x01,
	0x22,
	sizeof(special_hid_desc), 0x00,

	7, 0x05,
	0x81,
	0x03,
	0x01, 0x00,
	100,
};

#define STR_MANUFACTURER u"MiniViz"
#define STR_PRODUCT      u"MiniViz Agent LED"
#define STR_SERIAL       u"AGENTLED001"

struct usb_string_descriptor_struct {
	uint8_t bLength;
	uint8_t bDescriptorType;
	uint16_t wString[];
};
const static struct usb_string_descriptor_struct string0 __attribute__((section(".rodata"))) = {
	4, 3, {0x0409}
};
const static struct usb_string_descriptor_struct string1 __attribute__((section(".rodata"))) = {
	sizeof(STR_MANUFACTURER), 3, STR_MANUFACTURER
};
const static struct usb_string_descriptor_struct string2 __attribute__((section(".rodata"))) = {
	sizeof(STR_PRODUCT), 3, STR_PRODUCT
};
const static struct usb_string_descriptor_struct string3 __attribute__((section(".rodata"))) = {
	sizeof(STR_SERIAL), 3, STR_SERIAL
};

const static struct descriptor_list_struct {
	uint32_t	lIndexValue;
	const uint8_t	*addr;
	uint8_t		length;
} descriptor_list[] = {
	{0x00000100, device_descriptor, sizeof(device_descriptor)},
	{0x00000200, config_descriptor, sizeof(config_descriptor)},
	{0x00002200, special_hid_desc, sizeof(special_hid_desc)},
	{0x00002100, config_descriptor + 18, 9 },

	{0x00000300, (const uint8_t *)&string0, 4},
	{0x04090301, (const uint8_t *)&string1, sizeof(STR_MANUFACTURER)},
	{0x04090302, (const uint8_t *)&string2, sizeof(STR_PRODUCT)},
	{0x04090303, (const uint8_t *)&string3, sizeof(STR_SERIAL)}
};
#define DESCRIPTOR_LIST_ENTRIES ((sizeof(descriptor_list))/(sizeof(struct descriptor_list_struct)) )

#endif // INSTANCE_DESCRIPTORS

#endif

#endif
