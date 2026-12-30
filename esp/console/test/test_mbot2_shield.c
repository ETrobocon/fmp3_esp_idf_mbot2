/*
 *  neurons.c・mbot2_shield.c のホスト単体テスト
 *
 *  応答のバイト列は 2026-12-28 に実機（CyberPi + mBot2 Shield + mBuild モジュール 2 個）
 *  で受信したもの。送る側の期待値は CyberPi_mBot2_Shield_protocol.md §10 の例。
 */
#include <stdio.h>
#include <string.h>
#include "mbot2_shield.h"
#include "mbot2_uart.h"

#define CHECK(c) do { if (!(c)) { printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

/* 偽の UART: 送信を記録し，要求と一致したフレームに決まった応答を返す */
typedef struct {
	const char	*req, *rep;
} script_t;

static const script_t	*script;
static uint8_t			tx[MBOT2_NUM_BUS][1024], rx[1024];
static int				tx_len[MBOT2_NUM_BUS], rx_len, rx_pos;
static uint32_t			waited;

static int
unhex(const char *s, uint8_t *out)
{
	int			n = 0;
	unsigned	v;

	while (sscanf(s, " %2x", &v) == 1) {
		out[n++] = (uint8_t) v;
		s += strspn(s, " ");
		s += strcspn(s, " ");
	}
	return n;
}

void
mbot2_uart_write(int bus, const uint8_t *data, int len)
{
	uint8_t	want[64];
	int		i;

	memcpy(&tx[bus][tx_len[bus]], data, (size_t) len);
	tx_len[bus] += len;
	for (i = 0; bus == 1 && script != NULL && script[i].req != NULL; i++) {
		if (unhex(script[i].req, want) == len && memcmp(want, data, (size_t) len) == 0) {
			rx_len += unhex(script[i].rep, &rx[rx_len]);
		}
	}
}

int
mbot2_uart_read(int bus)
{
	return (bus == 1 && rx_pos < rx_len) ? rx[rx_pos++] : -1;
}

void
mbot2_uart_wait_ms(uint32_t ms)
{
	waited += ms;
}

static void
reset(const script_t *s)
{
	script = s;
	memset(tx_len, 0, sizeof(tx_len));
	rx_len = rx_pos = 0;
	waited = 0U;
}

static int
sent(int bus, const char *hex)
{
	uint8_t	want[128];
	int		n = unhex(hex, want);

	return n == tx_len[bus] && memcmp(want, tx[bus], (size_t) n) == 0;
}

static int
test_value(void)
{
	uint8_t	b[5];

	CHECK(neurons_float_from_int(0) == 0U);
	CHECK(neurons_float_from_int(50) == 0x42480000U);
	CHECK(neurons_float_from_int(-20) == 0xC1A00000U);
	CHECK(neurons_float_from_int(1) == 0x3F800000U);
	CHECK(neurons_float_from_int(16777216) == 0x4B800000U);
	CHECK(neurons_float_to_milli(0x42480000U) == 50000);
	CHECK(neurons_float_to_milli(0xC1A00000U) == -20000);
	CHECK(neurons_float_to_milli(0x80000000U) == 0);		/* 停止中の速度は -0.0 で届く */
	CHECK(neurons_float_to_milli(0x3F000000U) == 500);
	CHECK(neurons_float_to_milli(0x3A83126FU) == 1);
	CHECK(neurons_float_to_milli(0x00000001U) == 0);
	CHECK(neurons_float_to_milli(0x7F800000U) == INT32_MAX);
	CHECK(neurons_float_to_milli(0x4A000000U) == 2097152000);
	CHECK(neurons_float_to_milli(0x4A800000U) == INT32_MAX);
	CHECK(neurons_put(b, (uint32_t) -90, 5) == b + 5);
	CHECK((int32_t) neurons_get(b, 5) == -90);
	return 0;
}

static int
test_parser(void)
{
	neurons_parser_t	p;
	uint8_t				f[NEURONS_FRAME_MAX + 80];
	int					i, n, r = 0;

	neurons_parser_init(&p);
	/* 途中から始まる・途中で切れる・その直後の正しいフレーム */
	n = unhex("07 7F F7 F0 01 10 F0 01 10 67 07 7F F7", f);
	for (i = 0; i < n; i++) {
		r = neurons_parse(&p, f[i]);
		CHECK(r == ((i == n - 1) ? 4 : 0));
	}
	CHECK(p.buf[0] == 1U && p.buf[2] == 0x67U);
	n = unhex("F0 01 10 67 07 7E F7", f);				/* チェックサム違い */
	for (i = 0; i < n; i++) {
		r = neurons_parse(&p, f[i]);
	}
	CHECK(r == -1);
	(void) neurons_parse(&p, 0xF0U);					/* 終わりのない長いデータ */
	for (i = 0, r = 0; i < 200; i++) {
		r += neurons_parse(&p, 0x11U);
	}
	CHECK(r == -1);
	CHECK(neurons_frame(f, f, 0) == 0 && neurons_frame(f, f, NEURONS_PAYLOAD_MAX + 1) == 0);
	return 0;
}

static int
test_servo(void)
{
	static const script_t	real[] = {		/* 一度も指令していないときの応答（実機） */
		{ "F0 01 67 07 5A 03 4C F7", "F0 01 67 07 5A 03 00 00 4C F7" },
		{ "F0 01 67 07 5A 04 4D F7", "F0 01 67 07 5A 03 00 00 4C F7" },		/* 番号違い（作った応答） */
		{ NULL, NULL }
	};
	const mbot2_dev_t	sh = { 1, 1U }, none = { -1, 0U };
	int32_t				deg = -1;

	reset(real);
	CHECK(mbot2_servo_get(&sh, 3, &deg) && deg == 0);
	CHECK(!mbot2_servo_get(&sh, 4, &deg) && !mbot2_servo_get(&sh, 5, &deg));
	reset(NULL);
	CHECK(mbot2_servo_set(&sh, 3, 90) && sent(1, "F0 01 67 07 51 03 5A 00 1D F7"));
	reset(NULL);
	CHECK(mbot2_servo_set(&sh, 4, 180) && sent(1, "F0 01 67 07 51 04 34 01 79 F7"));
	reset(NULL);
	CHECK(mbot2_servo_release(&sh, 4) && sent(1, "F0 01 67 07 55 04 48 F7"));
	/* 番号 0（すべて）と範囲外の角度は送らない */
	reset(NULL);
	CHECK(!mbot2_servo_set(&sh, 0, 90) && !mbot2_servo_set(&sh, 5, 90));
	CHECK(!mbot2_servo_set(&sh, 3, -1) && !mbot2_servo_set(&sh, 3, 181));
	CHECK(!mbot2_servo_release(&sh, 0) && !mbot2_servo_set(&none, 3, 90) && !mbot2_servo_release(&none, 3));
	CHECK(tx_len[0] == 0 && tx_len[1] == 0);
	return 0;
}

static int
test_quad(void)
{
	static const script_t	real[] = {
		{ "F0 FF 10 00 0F F7", "F0 02 10 63 0F 04 F7 F0 03 10 63 20 16 F7 F0 01 10 67 07 7F F7" },
		{ "F0 03 63 20 07 0D F7", "F0 03 63 20 07 10 00 1E 00 29 00 6E 00 00 00 00 00 00 00 00 02 04 04 00 5C F7" },
		{ "F0 03 63 20 08 0E F7", "F0 03 63 20 08 43 01 1B 00 1C 00 65 00 0C 01 47 00 71 01 34 01 3D 00 30 01 35 01 2B 01 39 F7" },
		{ NULL, NULL }
	};
	static const script_t	made[] = {		/* 作った応答: 白黒とずれ（-300）の位置を確かめる */
		{ "F0 03 63 20 07 0D F7", "F0 03 63 20 07 16 00 35 00 2A 00 42 01 00 01 01 00 54 7D 03 00 09 09 07 34 F7" },
		{ NULL, NULL }
	};
	mbot2_dev_t		dev;
	mbot2_quad_t	q;
	uint16_t		rgb[MBOT2_QUAD_CH][3];

	reset(real);
	CHECK(mbot2_quad_probe(&dev, 1000U) && dev.bus == 1 && dev.id == 3U);
	CHECK(mbot2_quad_read(&dev, &q) && q.offset == 0);
	CHECK(q.intensity[0] == 16U && q.intensity[1] == 30U && q.intensity[2] == 41U && q.intensity[3] == 110U);
	CHECK(q.white[0] == 0U && q.white[3] == 0U);
	CHECK(q.color[0] == 2U && q.color[1] == 4U && q.color[2] == 4U && q.color[3] == 0U);
	CHECK(mbot2_quad_rgb(&dev, rgb));
	CHECK(rgb[0][0] == 195U && rgb[0][1] == 27U && rgb[0][2] == 28U);
	CHECK(rgb[1][0] == 101U && rgb[1][1] == 140U && rgb[1][2] == 71U);
	CHECK(rgb[3][0] == 176U && rgb[3][1] == 181U && rgb[3][2] == 171U);
	reset(made);
	CHECK(mbot2_quad_read(&dev, &q) && q.offset == -300 && q.intensity[3] == 194U);
	CHECK(q.white[0] == 0U && q.white[1] == 1U && q.white[2] == 1U && q.white[3] == 0U);
	CHECK(q.color[0] == 0U && q.color[1] == 9U && q.color[3] == 7U);
	reset(NULL);
	CHECK(!mbot2_quad_read(&dev, &q) && !mbot2_quad_rgb(&dev, rgb));
	CHECK(strcmp(mbot2_quad_color_name(9U), "blk") == 0 && strcmp(mbot2_quad_color_name(10U), "???") == 0);
	return 0;
}

static int
test_shield(void)
{
	static const script_t	real[] = {
		{ "F0 FF 10 00 0F F7", "F0 02 10 63 0F 04 F7 F0 03 10 63 20 16 F7 F0 01 10 67 07 7F F7" },
		{ "F0 01 67 07 71 60 F7", "F0 02 63 0F 01 27 73 75 10 04 18 F7 F0 01 67 07 71 5F 37 1E 04 04 1C F7" },
		{ "F0 01 67 07 1A 01 0A F7", "F0 01 67 07 1A 00 00 00 00 00 00 09 F7" },
		{ "F0 01 67 07 1A 02 0B F7", "F0 01 67 07 1A 01 00 00 00 00 00 0A F7" },
		{ "F0 01 67 07 1B 02 0C F7", "F0 01 67 07 1B 01 00 00 00 00 08 13 F7" },
		{ "F0 02 63 0F 01 75 F7", "F0 02 63 0F 01 00 00 58 1C 04 6D F7" },
		{ NULL, NULL }
	};
	static const script_t	near[] = {		/* 別の装置の同じ番号の応答は無視する */
		{ "F0 02 63 0F 01 75 F7", "F0 03 63 0F 01 00 00 58 1C 04 6E F7 F0 02 63 0F 01 27 73 75 10 04 18 F7" },
		{ NULL, NULL }
	};
	static const script_t	wrong[] = {		/* EM1 に EM2 の値が返る */
		{ "F0 01 67 07 1A 01 0A F7", "F0 01 67 07 1A 01 00 00 00 00 00 0A F7" },
		{ NULL, NULL }
	};
	mbot2_dev_t	sh, us;
	int32_t			v = 123;

	reset(real);
	CHECK(mbot2_shield_probe(&sh, 1000U) && sh.bus == 1 && sh.id == 1U && waited < 100U);
	CHECK(mbot2_battery_mv(&sh, &v) && v > 4000 && v < 4400);
	CHECK(mbot2_motor_get_angle(&sh, 1, &v) && v == 0);
	CHECK(mbot2_motor_get_angle(&sh, 2, &v) && v == 0);
	CHECK(mbot2_motor_get_speed(&sh, 2, &v) && v == 0);
	waited = 0U;
	CHECK(!mbot2_motor_get_speed(&sh, 1, &v) && waited == MBOT2_REPLY_MS);	/* 応答なし */

	CHECK(mbot2_ultrasonic_probe(&us, 1000U) && us.bus == 1 && us.id == 2U);
	CHECK(mbot2_ultrasonic_mm(&us, &v) && v == MBOT2_ULTRASONIC_MAX_MM);
	reset(real);
	CHECK(mbot2_ultrasonic_init(&us, 1000U) && us.id == 2U);
	CHECK(sent(1, "F0 FF 10 00 0F F7 F0 02 11 13 F7 F0 FF 10 00 0F F7"));
	reset(near);
	CHECK(mbot2_ultrasonic_mm(&us, &v) && v == 394);

	reset(wrong);
	CHECK(!mbot2_motor_get_angle(&sh, 1, &v));

	reset(NULL);
	CHECK(mbot2_motor_speed(&sh, 1, 50) && sent(1, "F0 01 67 07 13 01 00 00 20 12 04 39 F7"));
	CHECK(!mbot2_motor_speed(&sh, 0, 50) && !mbot2_motor_speed(&sh, 3, 50));
	CHECK(!mbot2_motor_speed(&sh, 1, 241) && !mbot2_motor_speed(&sh, 1, -241));
	reset(NULL);							/* 左右とも符号を変えずに送る */
	CHECK(mbot2_drive(&sh, 50, -20, 1000U));
	CHECK(sent(1, "F0 01 67 07 05 00 00 20 12 04 00 00 00 0D 0C 68 07 00 00 00 00 00 00 00 32 F7"));
	CHECK(!mbot2_drive(&sh, 50, 50, 0U) && !mbot2_drive(&sh, 50, 50, 3600001U));
	CHECK(!mbot2_drive(&sh, 241, 0, 100U) && !mbot2_drive(&sh, 0, -241, 100U));
	reset(NULL);
	mbot2_motor_stop(&sh);
	CHECK(tx_len[0] == 0);
	CHECK(sent(1, "F0 01 67 07 09 00 00 78 F7 F0 01 67 07 12 00 00 00 00 00 00 00 00 00 00 01 F7"));

	reset(NULL);
	CHECK(!mbot2_shield_probe(&sh, 300U) && sh.bus < 0);
	CHECK(!mbot2_motor_speed(&sh, 1, 10) && !mbot2_battery_mv(&sh, &v));
	reset(NULL);
	mbot2_motor_stop(&sh);						/* 見つかっていなくても両方へ停止を送る */
	CHECK(tx_len[0] == tx_len[1] && tx[0][1] == 0xFFU && tx[1][1] == 0xFFU);
	return 0;
}

int
main(void)
{
	return test_value() | test_parser() | test_shield() | test_servo() | test_quad();
}
