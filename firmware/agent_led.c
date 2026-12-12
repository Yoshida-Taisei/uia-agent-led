#include "ch32fun.h"
#include <string.h>
#include "rv003usb.h"

// 外付け LED（アノード側に抵抗、カソードは GND）。UIAPduino Pro Micro の D9/D8/D7/D5 に対応。
#define PIN_ONBOARD PC0 // 基板上の LED3（Arduino ピン 2）
#define PIN_BLUE   PC3
#define PIN_GREEN  PC5
#define PIN_YELLOW PC6
#define PIN_RED    PC7

enum agent_state {
	STATE_OFF = 0,
	STATE_WORKING = 1,   // 作業中: 青ゆっくり点滅
	STATE_DONE = 2,      // 完了: 緑点灯
	STATE_ATTENTION = 3, // 承認・質問待ち: 黄高速点滅
	STATE_ERROR = 4,     // エラー: 赤点灯
};

// scratch[0] = report ID, scratch[1] = state, scratch[2..7] = 予約
#define REPORT_LEN 8
#define REPORT_ID  0xAA // usb_config.h の AGENT_LED_REPORT_ID と一致させる
static uint8_t scratch[REPORT_LEN];
static volatile uint8_t state = STATE_OFF;

static void leds(int blue, int green, int yellow, int red)
{
	funDigitalWrite(PIN_BLUE, blue);
	funDigitalWrite(PIN_GREEN, green);
	funDigitalWrite(PIN_YELLOW, yellow);
	funDigitalWrite(PIN_RED, red);
}

// 基板上 LED は色を持たないので、state を点滅パターンで表す
static void render(uint8_t s, uint32_t tick)
{
	uint8_t blue = 0, green = 0, yellow = 0, red = 0, onboard = 0;

	switch (s) {
	case STATE_WORKING: // ゆっくり点滅（1秒周期）
		blue = onboard = (tick % 100) < 50;
		break;
	case STATE_DONE: // 点灯
		green = onboard = 1;
		break;
	case STATE_ATTENTION: // 高速点滅（4Hz）
		yellow = onboard = (tick % 25) < 12;
		break;
	case STATE_ERROR: { // 3回点滅 → 停止のループ
		uint32_t p = tick % 150;
		red = 1;
		onboard = p < 15 || (p >= 30 && p < 45) || (p >= 60 && p < 75);
		break;
	}
	}
	leds(blue, green, yellow, red);
	funDigitalWrite(PIN_ONBOARD, onboard);
}

int main()
{
	SystemInit();
	Delay_Ms(100); // バスのリセット後に再列挙させるための待ち
	usb_setup();

	funGpioInitAll();
	funPinMode(PIN_ONBOARD, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funPinMode(PIN_BLUE,   GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funPinMode(PIN_GREEN,  GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funPinMode(PIN_YELLOW, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funPinMode(PIN_RED,    GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);

	// 起動時に全点灯 → 消灯して配線確認できるようにする
	leds(1, 1, 1, 1);
	Delay_Ms(300);
	leds(0, 0, 0, 0);

	uint32_t tick = 0;
	while (1) {
		render(state, tick);
		tick++;
		Delay_Ms(10); // USB は割り込みで処理される
	}
}

void usb_handle_user_in_request(struct usb_endpoint *e, uint8_t *scratchpad, int endp, uint32_t sendtok, struct rv003usb_internal *ist)
{
	if (endp) {
		usb_send_empty(sendtok);
	}
}

void usb_handle_user_data(struct usb_endpoint *e, int current_endpoint, uint8_t *data, int len, struct rv003usb_internal *ist)
{
	int offset = e->count << 3;
	int torx = e->max_len - offset;
	if (torx > len) torx = len;
	if (torx > 0) {
		memcpy(scratch + offset, data, torx);
		e->count++;
		if ((e->count << 3) >= e->max_len) {
			state = scratch[1];
		}
	}
}

void usb_handle_hid_get_report_start(struct usb_endpoint *e, int reqLen, uint32_t lValueLSBIndexMSB)
{
	if (reqLen > REPORT_LEN) reqLen = REPORT_LEN;
	scratch[0] = REPORT_ID;
	scratch[1] = state;
	e->opaque = scratch;
	e->max_len = reqLen;
}

void usb_handle_hid_set_report_start(struct usb_endpoint *e, int reqLen, uint32_t lValueLSBIndexMSB)
{
	if (reqLen > REPORT_LEN) reqLen = REPORT_LEN;
	e->max_len = reqLen;
}

void usb_handle_other_control_message(struct usb_endpoint *e, struct usb_urb *s, struct rv003usb_internal *ist)
{
}
