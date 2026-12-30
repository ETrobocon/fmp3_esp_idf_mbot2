/*
 *  mBot2 の超音波センサーと Quad RGB センサー。説明は mbot2_sensor.h。
 */
#include <stddef.h>
#include "mbot2_sensor.h"
#include "mbot2_uart.h"

#define CMD_US_GET_CM		0x01U
#define CMD_US_SET_LED		0x02U
#define CMD_US_GET_LED		0x03U
#define CMD_US_ADD_LED		0x04U
#define CMD_US_REPORT		0x7FU

#define CMD_QUAD_STUDY		0x01U
#define CMD_QUAD_CALIBRATE	0x02U
#define CMD_QUAD_INTENSITY	0x03U
#define CMD_QUAD_WHITE		0x04U
#define CMD_QUAD_OFFSET		0x05U
#define CMD_QUAD_COLOR		0x06U
#define CMD_QUAD_ALL		0x07U
#define CMD_QUAD_RGB		0x08U
#define CMD_QUAD_EVM		0x09U
#define CMD_QUAD_REFLECT	0x0AU
#define CMD_QUAD_LIGHT		0x10U
#define CMD_QUAD_RGB_LIGHT	0x11U

#define RESET_WAIT_MS		100U		/* 再起動の命令を送ってから探し直すまで */

bool
mbot2_ultrasonic_probe(mbot2_dev_t *us, uint32_t timeout_ms)
{
	return mbot2_dev_probe(us, MBOT2_KIND_ULTRASONIC, timeout_ms);
}

bool
mbot2_ultrasonic_init(mbot2_dev_t *us, uint32_t timeout_ms)
{
	if (!mbot2_ultrasonic_probe(us, timeout_ms)) {
		return false;
	}
	(void) mbot2_dev_reset(us);
	mbot2_uart_wait_ms(RESET_WAIT_MS);
	return mbot2_ultrasonic_probe(us, timeout_ms);
}

/* cm の float で届く。1/1000cm → mm */
static int32_t
to_mm(const uint8_t *d)
{
	return (neurons_float_to_milli(neurons_get(d, 5)) + 50) / 100;
}

bool
mbot2_ultrasonic_mm(const mbot2_dev_t *us, int32_t *mm)
{
	const uint8_t	*d = mbot2_dev_query(us, MBOT2_KIND_ULTRASONIC, CMD_US_GET_CM, 5, "");

	if (d == NULL) {
		return false;
	}
	*mm = to_mm(d);
	return true;
}

static bool
send_led(const mbot2_dev_t *us, uint8_t cmd, const int v[MBOT2_ULTRASONIC_LEDS], int min)
{
	int		i;

	for (i = 0; i < MBOT2_ULTRASONIC_LEDS; i++) {
		if (v[i] < min || v[i] > MBOT2_ULTRASONIC_LED_MAX) {
			return false;
		}
	}
	return mbot2_dev_send(us, MBOT2_KIND_ULTRASONIC, cmd, "bbbbbbbb",
							v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
}

bool
mbot2_ultrasonic_led_set(const mbot2_dev_t *us, const uint8_t val[MBOT2_ULTRASONIC_LEDS])
{
	int		v[MBOT2_ULTRASONIC_LEDS], i;

	for (i = 0; i < MBOT2_ULTRASONIC_LEDS; i++) {
		v[i] = val[i];
	}
	return send_led(us, CMD_US_SET_LED, v, 0);
}

bool
mbot2_ultrasonic_led_add(const mbot2_dev_t *us, const int8_t diff[MBOT2_ULTRASONIC_LEDS])
{
	int		v[MBOT2_ULTRASONIC_LEDS], i;

	for (i = 0; i < MBOT2_ULTRASONIC_LEDS; i++) {
		v[i] = diff[i];
	}
	return send_led(us, CMD_US_ADD_LED, v, -MBOT2_ULTRASONIC_LED_MAX);
}

bool
mbot2_ultrasonic_led_get(const mbot2_dev_t *us, uint8_t val[MBOT2_ULTRASONIC_LEDS])
{
	const uint8_t	*d = mbot2_dev_query(us, MBOT2_KIND_ULTRASONIC, CMD_US_GET_LED,
										2 * MBOT2_ULTRASONIC_LEDS, "");
	int				i;

	for (i = 0; d != NULL && i < MBOT2_ULTRASONIC_LEDS; i++) {
		val[i] = (uint8_t) neurons_get(d + 2 * i, 2);
	}
	return d != NULL;
}

bool
mbot2_ultrasonic_report(const mbot2_dev_t *us, int mode, uint32_t period_ms)
{
	return mbot2_dev_report(us, MBOT2_KIND_ULTRASONIC, CMD_US_REPORT, mode, period_ms);
}

bool
mbot2_ultrasonic_decode(const mbot2_msg_t *msg, int32_t *mm)
{
	if (msg->kind != MBOT2_KIND_ULTRASONIC || msg->cmd != CMD_US_GET_CM || msg->len != 5U) {
		return false;
	}
	*mm = to_mm(msg->data);
	return true;
}

bool
mbot2_quad_probe(mbot2_dev_t *q, uint32_t timeout_ms)
{
	return mbot2_dev_probe(q, MBOT2_KIND_QUAD, timeout_ms);
}

static void
get_short4(const uint8_t *d, uint16_t val[MBOT2_QUAD_CH])
{
	int		i;

	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		val[i] = (uint16_t) neurons_get(d + 2 * i, 2);
	}
}

static void
get_byte4(const uint8_t *d, uint8_t val[MBOT2_QUAD_CH])
{
	int		i;

	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		val[i] = d[i];
	}
}

static int32_t
get_offset(const uint8_t *d)
{
	return (int16_t) (uint16_t) neurons_get(d, 3);
}

/* 明るさ 2 バイト x4，白黒 1 バイト x4，ずれ 3 バイト（int16），色 1 バイト x4 */
static void
get_all(const uint8_t *d, mbot2_quad_t *val)
{
	get_short4(d, val->intensity);
	get_byte4(d + 8, val->white);
	val->offset = get_offset(d + 12);
	get_byte4(d + 15, val->color);
}

static const uint8_t *
query_quad(const mbot2_dev_t *q, uint8_t cmd, int want)
{
	return mbot2_dev_query(q, MBOT2_KIND_QUAD, cmd, want, "");
}

bool
mbot2_quad_read(const mbot2_dev_t *q, mbot2_quad_t *val)
{
	const uint8_t	*d = query_quad(q, CMD_QUAD_ALL, 19);

	if (d != NULL) {
		get_all(d, val);
	}
	return d != NULL;
}

static bool
query_short4(const mbot2_dev_t *q, uint8_t cmd, uint16_t val[MBOT2_QUAD_CH])
{
	const uint8_t	*d = query_quad(q, cmd, 8);

	if (d != NULL) {
		get_short4(d, val);
	}
	return d != NULL;
}

static bool
query_byte4(const mbot2_dev_t *q, uint8_t cmd, uint8_t val[MBOT2_QUAD_CH])
{
	const uint8_t	*d = query_quad(q, cmd, 4);

	if (d != NULL) {
		get_byte4(d, val);
	}
	return d != NULL;
}

bool
mbot2_quad_intensity(const mbot2_dev_t *q, uint16_t val[MBOT2_QUAD_CH])
{
	return query_short4(q, CMD_QUAD_INTENSITY, val);
}

bool
mbot2_quad_white(const mbot2_dev_t *q, uint8_t val[MBOT2_QUAD_CH])
{
	return query_byte4(q, CMD_QUAD_WHITE, val);
}

bool
mbot2_quad_offset(const mbot2_dev_t *q, int32_t *offset)
{
	const uint8_t	*d = query_quad(q, CMD_QUAD_OFFSET, 3);

	if (d != NULL) {
		*offset = get_offset(d);
	}
	return d != NULL;
}

bool
mbot2_quad_color(const mbot2_dev_t *q, uint8_t val[MBOT2_QUAD_CH])
{
	return query_byte4(q, CMD_QUAD_COLOR, val);
}

bool
mbot2_quad_rgb(const mbot2_dev_t *q, uint16_t rgb[MBOT2_QUAD_CH][3])
{
	const uint8_t	*d = query_quad(q, CMD_QUAD_RGB, 24);
	int				i;

	for (i = 0; d != NULL && i < MBOT2_QUAD_CH * 3; i++) {
		rgb[i / 3][i % 3] = (uint16_t) neurons_get(d + 2 * i, 2);
	}
	return d != NULL;
}

bool
mbot2_quad_evm(const mbot2_dev_t *q, uint16_t val[MBOT2_QUAD_CH])
{
	return query_short4(q, CMD_QUAD_EVM, val);
}

bool
mbot2_quad_reflect(const mbot2_dev_t *q, uint16_t val[MBOT2_QUAD_CH])
{
	return query_short4(q, CMD_QUAD_REFLECT, val);
}

const char *
mbot2_quad_color_name(uint8_t color)
{
	static const char *const	name[] = {
		"wht", "pur", "red", "org", "yel", "grn", "cyn", "blu", "pnk", "blk"
	};

	return (color < sizeof(name) / sizeof(name[0])) ? name[color] : "???";
}

bool
mbot2_quad_calibrate(const mbot2_dev_t *q)
{
	return mbot2_dev_send(q, MBOT2_KIND_QUAD, CMD_QUAD_CALIBRATE, "");
}

bool
mbot2_quad_study(const mbot2_dev_t *q)
{
	return mbot2_dev_send(q, MBOT2_KIND_QUAD, CMD_QUAD_STUDY, "");
}

bool
mbot2_quad_light_color(const mbot2_dev_t *q, int val)
{
	return val >= 0 && val <= 127 && mbot2_dev_send(q, MBOT2_KIND_QUAD, CMD_QUAD_LIGHT, "B", val);
}

bool
mbot2_quad_rgb_color(const mbot2_dev_t *q, int val)
{
	return val >= 0 && val <= 127 && mbot2_dev_send(q, MBOT2_KIND_QUAD, CMD_QUAD_RGB_LIGHT, "B", val);
}

bool
mbot2_quad_report(const mbot2_dev_t *q, mbot2_quad_report_t item, int mode, uint32_t period_ms)
{
	if (item < MBOT2_QUAD_REPORT_ALL || item > MBOT2_QUAD_REPORT_INTENSITY) {
		return false;
	}
	return mbot2_dev_report(q, MBOT2_KIND_QUAD, (uint8_t) item, mode, period_ms);
}

bool
mbot2_quad_decode(const mbot2_msg_t *msg, mbot2_quad_t *val)
{
	if (msg->kind != MBOT2_KIND_QUAD) {
		return false;
	}
	if (msg->cmd == CMD_QUAD_ALL && msg->len == 19U) {
		get_all(msg->data, val);
	}
	else if (msg->cmd == CMD_QUAD_INTENSITY && msg->len == 8U) {
		get_short4(msg->data, val->intensity);
	}
	else if (msg->cmd == CMD_QUAD_WHITE && msg->len == 4U) {
		get_byte4(msg->data, val->white);
	}
	else if (msg->cmd == CMD_QUAD_OFFSET && msg->len == 3U) {
		val->offset = get_offset(msg->data);
	}
	else if (msg->cmd == CMD_QUAD_COLOR && msg->len == 4U) {
		get_byte4(msg->data, val->color);
	}
	else {
		return false;
	}
	return true;
}
