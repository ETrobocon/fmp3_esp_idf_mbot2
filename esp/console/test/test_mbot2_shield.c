/*
 *  neurons.c・mbot2_shield.c のホスト単体テスト
 *
 *  応答のバイト列は 2026-12-28 に実機（CyberPi + mBot2 Shield + mBuild モジュール 2 個）
 *  で受信したもの。送る側の期待値は CyberPi_mBot2_Shield_protocol.md §10 の例と，
 *  §7・§8・§12 の番号と型から手で組んだペイロード。
 */
#include <stdio.h>
#include <string.h>
#include "mbot2_sensor.h"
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
static const char		*any_rep;		/* answer() */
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
	uint8_t	want[NEURONS_PAYLOAD_MAX];
	int		i;

	memcpy(&tx[bus][tx_len[bus]], data, (size_t) len);
	tx_len[bus] += len;
	if (bus == 1 && any_rep != NULL) {
		rx_len += neurons_frame(&rx[rx_len], want, unhex(any_rep, want));
		any_rep = NULL;
	}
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
	any_rep = NULL;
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

/* 送ったのがペイロード hex の 1 フレームだけか（チェックサムは neurons_frame() で付ける）。記録は消す */
static int
sent1(const char *hex)
{
	uint8_t	want[NEURONS_PAYLOAD_MAX], f[NEURONS_FRAME_MAX];
	int		n = neurons_frame(f, want, unhex(hex, want));
	int		ok = n == tx_len[1] && tx_len[0] == 0 && memcmp(f, tx[1], (size_t) n) == 0;

	reset(NULL);
	return ok;
}

/* 次に何を送っても，ペイロード hex の応答が届くようにする */
static void
answer(const char *hex)
{
	reset(NULL);
	any_rep = hex;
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
	/*  前の検出への遅れた返事だけでは，見つけたことにしない（再起動中のセンサーを取り違えない） */
	reset(NULL);
	rx_len = unhex("F0 03 10 63 0F 05 F7", rx);
	CHECK(!mbot2_ultrasonic_probe(&us, 100U));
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

/*
 *  Shield の，送るだけの命令。値の並びは §5: 50.0=00 00 20 12 04，-20.0=00 00 00 0D 0C，
 *  1000ms=68 07 00 00 00，100ms=64 00，200ms=48 01，-90（int32）=26 7F 7F 7F 0F
 */
static int
test_shield_send(void)
{
	const mbot2_dev_t	sh = { 1, 1U }, none = { -1, 0U };
	const int			set[4] = { 0, 90, 128, 180 }, add[4] = { -180, -1, 0, 180 }, bad[4] = { 0, 0, 0, 181 };
	uint8_t				data[128];
	char				hex[17 + 127 * 3 + 1];
	int					i, len;

	reset(NULL);
	CHECK(mbot2_forward(&sh, 50, 1000U, 100U, 200U) && sent1("01 67 07 01 00 00 20 12 04 68 07 00 00 00 64 00 48 01"));
	CHECK(mbot2_backward(&sh, 50, 1000U, 100U, 200U) && sent1("01 67 07 02 00 00 20 12 04 68 07 00 00 00 64 00 48 01"));
	CHECK(mbot2_turn_left(&sh, -20, 1000U, 0U, 0U) && sent1("01 67 07 03 00 00 00 0D 0C 68 07 00 00 00 00 00 00 00"));
	CHECK(mbot2_turn_right(&sh, 50, 1000U, 0U, 0U) && sent1("01 67 07 04 00 00 20 12 04 68 07 00 00 00 00 00 00 00"));
	CHECK(mbot2_drive_ramp(&sh, 50, -20, 1000U, 100U, 200U)
			&& sent1("01 67 07 05 00 00 20 12 04 00 00 00 0D 0C 68 07 00 00 00 64 00 48 01"));
	CHECK(mbot2_straight(&sh, -90, 1000U, 100U, 200U) && sent1("01 67 07 06 26 7F 7F 7F 0F 68 07 00 00 00 64 00 48 01"));
	CHECK(mbot2_turn(&sh, 90, 1000U, 0U, 0U) && sent1("01 67 07 07 5A 00 00 00 00 68 07 00 00 00 00 00 00 00"));
	CHECK(mbot2_drive_stop(&sh, 200U) && sent1("01 67 07 09 48 01"));

	CHECK(mbot2_motor_power(&sh, 2, -20) && sent1("01 67 07 11 02 00 00 00 0D 0C"));
	CHECK(mbot2_motor_power_both(&sh, 50, -20) && sent1("01 67 07 12 00 00 20 12 04 00 00 00 0D 0C"));
	CHECK(mbot2_motor_turn(&sh, 2, -90, 1000U, 100U, 200U)
			&& sent1("01 67 07 14 02 26 7F 7F 7F 0F 68 07 00 00 00 64 00 48 01"));
	CHECK(mbot2_motor_release(&sh, 1) && sent1("01 67 07 15 01"));
	CHECK(mbot2_motor_lock(&sh, 2, true) && sent1("01 67 07 16 02 01"));
	CHECK(mbot2_motor_lock(&sh, 2, false) && sent1("01 67 07 16 02 00"));
	CHECK(mbot2_motor_reset_angle(&sh, 1) && sent1("01 67 07 17 01"));
	CHECK(mbot2_motor_lock_power(&sh, 1, 30) && sent1("01 67 07 18 01 1E"));

	CHECK(mbot2_port_write(&sh, 2, true) && sent1("01 67 07 31 02 01"));
	CHECK(mbot2_port_pwm(&sh, 1, 50, 2000) && sent1("01 67 07 34 01 32 50 0F"));
	CHECK(mbot2_dc_stop(&sh, 2) && sent1("01 67 07 41 02"));
	CHECK(mbot2_dc_power(&sh, 1, 50) && sent1("01 67 07 42 01 00 00 20 12 04"));
	CHECK(mbot2_dc_power_both(&sh, 50, -20) && sent1("01 67 07 43 00 00 20 12 04 00 00 00 0D 0C"));
	CHECK(mbot2_dc_power_add(&sh, 2, -20) && sent1("01 67 07 44 02 00 00 00 0D 0C"));

	CHECK(mbot2_servo_set_all(&sh, set) && sent1("01 67 07 52 00 00 5A 00 00 01 34 01"));
	CHECK(mbot2_servo_add(&sh, 4, -90) && sent1("01 67 07 53 04 26 7F 03"));
	CHECK(mbot2_servo_add_all(&sh, add) && sent1("01 67 07 54 4C 7E 03 7F 7F 03 00 00 00 34 01 00"));
	CHECK(mbot2_servo_pulse(&sh, 1, 1500) && sent1("01 67 07 56 01 5C 0B"));

	CHECK(mbot2_strip_set(&sh, 2, 5, 255, 0, 128) && sent1("01 67 07 61 02 05 7F 01 00 00 00 01"));
	CHECK(mbot2_strip_off(&sh, 1) && sent1("01 67 07 62 01"));
	CHECK(mbot2_strip_set_color(&sh, 1, 0, MBOT2_RED, 255) && sent1("01 67 07 63 01 00 7F 01"));
	CHECK(mbot2_strip_set_color(&sh, 1, 3, MBOT2_GREEN, 1) && sent1("01 67 07 64 01 03 01 00"));
	CHECK(mbot2_strip_set_color(&sh, 1, 3, MBOT2_BLUE, 1) && sent1("01 67 07 65 01 03 01 00"));
	CHECK(mbot2_strip_add_color(&sh, 1, 3, MBOT2_RED, -90) && sent1("01 67 07 66 01 03 26 7F 03"));
	CHECK(mbot2_strip_add_color(&sh, 1, 3, MBOT2_GREEN, 1) && sent1("01 67 07 67 01 03 01 00 00"));
	CHECK(mbot2_strip_add_color(&sh, 1, 3, MBOT2_BLUE, 1) && sent1("01 67 07 68 01 03 01 00 00"));
	CHECK(mbot2_strip_mode(&sh, 1, MBOT2_STRIP_BREATHE) && sent1("01 67 07 69 01 04"));
	CHECK(mbot2_strip_brightness(&sh, 2, 100) && sent1("01 67 07 6B 02 64"));
	CHECK(mbot2_strip_add_brightness(&sh, 2, -100) && sent1("01 67 07 6C 02 1C 01"));
	CHECK(mbot2_strip_move(&sh, 1, -1, 127) && sent1("01 67 07 6E 01 7F 01 7F"));
	len = snprintf(hex, sizeof(hex), "01 67 07 6A 02 7F");
	for (i = 0; i < 127; i++) {
		len += snprintf(&hex[len], sizeof(hex) - (size_t) len, " 55");
	}
	memset(data, 0x55, sizeof(data));
	CHECK(mbot2_strip_block(&sh, 2, data, 127) && sent1(hex));
	data[126] = 0xF7U;

	/*  範囲外と，見つかっていない装置には何も送らない */
	CHECK(!mbot2_forward(&sh, 241, 1U, 0U, 0U) && !mbot2_forward(&sh, 1, 0U, 0U, 0U));
	CHECK(!mbot2_turn_left(&sh, 1, 3600001U, 0U, 0U) && !mbot2_turn_right(&sh, 1, 1U, 10001U, 0U));
	CHECK(!mbot2_drive_ramp(&sh, 1, 1, 1U, 0U, 10001U) && !mbot2_drive_stop(&sh, 10001U));
	CHECK(!mbot2_straight(&sh, 10001, 1U, 0U, 0U) && !mbot2_turn(&sh, -10001, 1U, 0U, 0U));
	CHECK(!mbot2_motor_power(&sh, 0, 1) && !mbot2_motor_power(&sh, 1, 101) && !mbot2_motor_power_both(&sh, 0, -101));
	CHECK(!mbot2_motor_turn(&sh, 3, 1, 1U, 0U, 0U) && !mbot2_motor_turn(&sh, 1, 10001, 1U, 0U, 0U));
	CHECK(!mbot2_motor_release(&sh, 0) && !mbot2_motor_lock(&sh, 3, true) && !mbot2_motor_reset_angle(&sh, 0));
	CHECK(!mbot2_motor_lock_power(&sh, 1, 128) && !mbot2_port_write(&sh, 3, true) && !mbot2_port_pwm(&sh, 1, 101, 1));
	CHECK(!mbot2_port_pwm(&sh, 1, 1, 2001) && !mbot2_dc_stop(&sh, 0) && !mbot2_dc_power(&sh, 1, -101));
	CHECK(!mbot2_dc_power_both(&sh, 101, 0) && !mbot2_dc_power_add(&sh, 1, 201));
	CHECK(!mbot2_servo_set_all(&sh, bad) && !mbot2_servo_add_all(&sh, bad) && !mbot2_servo_add(&sh, 5, 0));
	CHECK(!mbot2_servo_pulse(&sh, 1, 16384) && !mbot2_strip_set(&sh, 3, 0, 0, 0, 0) && !mbot2_strip_set(&sh, 1, 128, 0, 0, 0));
	CHECK(!mbot2_strip_add_color(&sh, 1, 1, MBOT2_RED, 256) && !mbot2_strip_set_color(&sh, 1, 1, (mbot2_color_t) 3, 0));
	CHECK(!mbot2_strip_mode(&sh, 1, (mbot2_strip_mode_t) 1) && !mbot2_strip_brightness(&sh, 1, 101));
	CHECK(!mbot2_strip_block(&sh, 1, data, 127) && !mbot2_strip_block(&sh, 1, data, 0) && !mbot2_strip_block(&sh, 1, data, -1));
	data[126] = 0U;
	CHECK(!mbot2_strip_block(&sh, 1, data, 128) && !mbot2_strip_move(&sh, 1, -129, 0) && !mbot2_strip_off(&sh, 0));
	CHECK(!mbot2_forward(&none, 1, 1U, 0U, 0U) && !mbot2_dc_stop(&none, 1) && !mbot2_strip_off(&none, 1));
	CHECK(tx_len[0] == 0 && tx_len[1] == 0);
	return 0;
}

/* Shield の，読む命令 */
static int
test_shield_get(void)
{
	static const script_t	real[] = {		/* 実機の応答 */
		{ "F0 01 67 07 0E 7D F7", "F0 01 67 07 0E 01 7E F7" },
		{ "F0 01 67 07 0F 7E F7", "F0 01 67 07 0F 01 00 02 04 00 05 F7" },
		{ "F0 01 67 07 1C 01 0C F7", "F0 01 67 07 1C 01 00 00 00 00 08 14 F7" },
		{ "F0 01 67 07 1C 02 0D F7", "F0 01 67 07 1C 02 00 00 00 00 08 15 F7" },
		{ "F0 01 67 07 5B 4A F7", "F0 01 67 07 5B 00 00 00 00 00 00 00 00 4A F7" },
		{ "F0 01 67 07 7B 6A F7", "F0 01 67 07 7B 01 01 01 04 71 F7" },
		{ NULL, NULL }
	};
	const mbot2_dev_t	sh = { 1, 1U };
	int32_t				v = -1, deg[4];
	uint8_t				b[5];
	bool				high = false;

	reset(real);
	CHECK(mbot2_board_type(&sh, &v) && v == 1);
	CHECK(mbot2_power_state_new(&sh, b) && b[0] == 1U && b[2] == 2U && b[3] == 4U && b[4] == 0U);
	CHECK(mbot2_power_state(&sh, b) && b[0] == 1U && b[3] == 4U);
	CHECK(mbot2_motor_get_power(&sh, 1, &v) && v == 0 && mbot2_motor_get_power(&sh, 2, &v) && v == 0);
	CHECK(mbot2_servo_get_all(&sh, deg) && deg[0] == 0 && deg[3] == 0);

	/*  ここからは作った応答 */
	answer("01 67 07 5B 00 00 5A 00 00 01 34 01");
	CHECK(mbot2_servo_get_all(&sh, deg) && deg[0] == 0 && deg[1] == 90 && deg[2] == 128 && deg[3] == 180);
	answer("01 67 07 1C 00 00 00 20 12 04");			/* 出力の応答は 1 始まり。0 なら別の番号 */
	CHECK(!mbot2_motor_get_power(&sh, 1, &v));
	answer("01 67 07 48 01 00 00 00 0D 0C");			/* DC モータは 0 始まりでも 1 始まりでも受ける */
	CHECK(mbot2_dc_get_power(&sh, 1, &v) && v == -20000);
	answer("01 67 07 48 01 00 00 20 12 04");
	CHECK(mbot2_dc_get_power(&sh, 2, &v) && v == 50000);
	answer("01 67 07 48 02 00 00 20 12 04");
	CHECK(!mbot2_dc_get_power(&sh, 1, &v));
	answer("01 67 07 32 02 01");
	CHECK(mbot2_port_read(&sh, 2, &high) && high);
	answer("01 67 07 33 01 00 00 20 12 04");
	CHECK(mbot2_port_analog(&sh, 1, &v) && v == 50000);
	answer("01 67 07 6D 01 32");
	CHECK(mbot2_strip_get_brightness(&sh, 1, &v) && v == 50);
	answer("01 67 07 79 30");
	CHECK(mbot2_battery_level(&sh, &v) && v == 48);
	answer("01 67 07 73 01");
	CHECK(mbot2_usb_state(&sh, &v) && v == 1);
	answer("01 67 07 75 00");
	CHECK(mbot2_switch_state(&sh, &v) && v == 0);
	answer("01 67 07 77 01");
	CHECK(mbot2_charge_state(&sh, &v) && v == 1);
	answer("01 67 07 7D 00 00 20 12 04");
	CHECK(mbot2_ext_battery_mv(&sh, &v) && v == 50000);
	answer("01 67 07 7F 0A");
	CHECK(mbot2_ext_battery_level(&sh, &v) && v == 10);
	answer("01 67 07 7F 0A 00");						/* 長さ違い */
	CHECK(!mbot2_ext_battery_level(&sh, &v));

	reset(NULL);										/* 範囲外は問い合わせない */
	CHECK(!mbot2_motor_get_angle(&sh, 0, &v) && !mbot2_motor_get_speed(&sh, 3, &v) && !mbot2_motor_get_power(&sh, 0, &v));
	CHECK(!mbot2_dc_get_power(&sh, 3, &v) && !mbot2_port_read(&sh, 0, &high) && !mbot2_port_analog(&sh, 3, &v));
	CHECK(!mbot2_strip_get_brightness(&sh, 3, &v) && tx_len[1] == 0);
	return 0;
}

static int
test_sensor(void)
{
	const mbot2_dev_t	us = { 1, 2U }, q = { 1, 3U };
	const uint8_t		led[8] = { 0, 100, 1, 2, 3, 4, 5, 6 }, over[8] = { 0, 0, 0, 0, 0, 0, 0, 101 };
	const int8_t		diff[8] = { -100, 100, -1, 0, 0, 0, 0, 0 };
	uint8_t				b[8];
	uint16_t			w[4];
	int32_t				v = 0;

	reset(NULL);
	CHECK(mbot2_ultrasonic_led_set(&us, led)
			&& sent1("02 63 0F 02 00 00 64 00 01 00 02 00 03 00 04 00 05 00 06 00"));
	CHECK(mbot2_ultrasonic_led_add(&us, diff)
			&& sent1("02 63 0F 04 1C 01 64 00 7F 01 00 00 00 00 00 00 00 00 00 00"));
	CHECK(!mbot2_ultrasonic_led_set(&us, over));
	CHECK(mbot2_ultrasonic_report(&us, MBOT2_REPORT_PERIOD, 100U) && sent1("02 63 0F 7F 02 64 00 00 00 00"));
	CHECK(!mbot2_ultrasonic_report(&us, 3, 100U) && !mbot2_ultrasonic_report(&us, 1, 9U));
	CHECK(mbot2_quad_calibrate(&q) && sent1("03 63 20 02") && mbot2_quad_study(&q) && sent1("03 63 20 01"));
	CHECK(mbot2_quad_light_color(&q, 1) && sent1("03 63 20 10 01") && mbot2_quad_rgb_color(&q, 2) && sent1("03 63 20 11 02"));
	CHECK(!mbot2_quad_light_color(&q, 128) && !mbot2_quad_rgb_color(&q, -1));
	CHECK(mbot2_quad_report(&q, MBOT2_QUAD_REPORT_OFFSET, MBOT2_REPORT_OFF, 10U) && sent1("03 63 20 7D 00 0A 00 00 00 00"));
	CHECK(!mbot2_quad_report(&q, (mbot2_quad_report_t) 0x7A, 1, 10U) && tx_len[1] == 0);

	answer("02 63 0F 03 50 00 50 00 50 00 50 00 50 00 50 00 50 00 64 00");
	CHECK(mbot2_ultrasonic_led_get(&us, b) && b[0] == 80U && b[7] == 100U);
	answer("03 63 20 03 10 00 1E 00 29 00 42 01");
	CHECK(mbot2_quad_intensity(&q, w) && w[0] == 16U && w[3] == 194U);
	answer("03 63 20 04 00 01 01 00");
	CHECK(mbot2_quad_white(&q, b) && b[0] == 0U && b[1] == 1U && b[3] == 0U);
	answer("03 63 20 05 54 7D 03");
	CHECK(mbot2_quad_offset(&q, &v) && v == -300);
	answer("03 63 20 06 02 04 09 00");
	CHECK(mbot2_quad_color(&q, b) && b[0] == 2U && b[2] == 9U);
	answer("03 63 20 09 01 00 02 00 03 00 04 00");
	CHECK(mbot2_quad_evm(&q, w) && w[0] == 1U && w[3] == 4U);
	answer("03 63 20 0A 00 00 00 00 00 00 05 00");
	CHECK(mbot2_quad_reflect(&q, w) && w[3] == 5U);
	reset(NULL);
	CHECK(!mbot2_quad_offset(&q, &v) && !mbot2_ultrasonic_led_get(&us, b));
	return 0;
}

/* 検出，汎用命令，自動送信 */
static int
test_dev(void)
{
	static const script_t	real[] = {		/* 実機の応答（配線をつなぎ直した後の並び） */
		{ "F0 FF 10 00 0F F7", "F0 01 10 67 07 7F F7 F0 02 10 63 20 15 F7 F0 03 10 63 0F 05 F7" },
		{ "F0 01 12 13 F7", "F0 01 12 1B 01 06 00 01 00 36 F7" },
		{ "F0 02 12 14 F7", "F0 02 12 1B 01 02 00 32 F7" },
		{ NULL, NULL }
	};
	const mbot2_dev_t	dev = { 1, 2U }, none = { -1, 0U };
	const uint8_t		data[5] = { 1U, 2U, 3U, 4U, 5U };
	mbot2_found_t		f[4];
	mbot2_msg_t			msg;
	mbot2_quad_t		q = { { 0U }, { 0U }, { 0U }, 7 };
	mbot2_power_item_t	item;
	uint8_t				b[8];
	int32_t				v = 0;
	char				hex[40];
	int					i;

	reset(real);									/* 3 回送られて同じ応答が届いても 3 台 */
	CHECK(mbot2_dev_scan(f, 4, 250U) == 3 && f[0].kind == MBOT2_KIND_SHIELD && f[1].kind == MBOT2_KIND_QUAD);
	CHECK(f[2].kind == MBOT2_KIND_ULTRASONIC && f[2].dev.id == 3U && f[2].dev.bus == 1);
	reset(real);
	CHECK(mbot2_dev_scan(f, 2, 250U) == 2);
	CHECK(mbot2_dev_version(&f[0].dev, b, 8) == 6 && b[0] == 0x1BU && b[2] == 6U);
	CHECK(mbot2_dev_version(&f[1].dev, b, 2) == 2);
	reset(NULL);
	CHECK(mbot2_dev_version(&dev, b, 8) == -1 && mbot2_dev_version(&none, b, 8) == -1);

	reset(NULL);
	CHECK(mbot2_dev_reset(&dev) && sent1("02 11"));
	CHECK(mbot2_dev_led(&dev, 255, 0, 128) && sent1("02 61 02 7F 01 00 00 00 01"));
	CHECK(mbot2_dev_ack(&dev, 1) && sent1("02 61 01 01") && !mbot2_dev_ack(&dev, 128));
	CHECK(mbot2_dev_handshake(&dev) && sent1("02 61 03"));
	CHECK(!mbot2_dev_reset(&none) && !mbot2_dev_led(&none, 0, 0, 0) && !mbot2_dev_handshake(&none));
	CHECK(tx_len[0] == 0 && tx_len[1] == 0);
	answer("02 14 05 04 03 02 01");
	CHECK(mbot2_dev_test(&dev, data, b) && b[0] == 5U && b[4] == 1U && !mbot2_dev_test(&dev, data, b));
	reset(NULL);
	CHECK(!mbot2_dev_send(&dev, 0x6320U, 1U, "?", 1) && tx_len[1] == 0);		/* 知らない型 */

	/*  要求していないもの: 距離（実機），エラー通知（実機），ずれ，電池 */
	reset(NULL);
	rx_len = unhex("F0 03 63 0F 01 43 16 76 10 04 59 F7 F0 02 15 13 2A F7", rx);
	CHECK(mbot2_dev_receive(&msg) && msg.kind == MBOT2_KIND_ULTRASONIC && msg.dev.id == 3U && msg.cmd == 1U);
	CHECK(mbot2_ultrasonic_decode(&msg, &v) && v > 100 && v < 1000 && !mbot2_quad_decode(&msg, &q));
	CHECK(mbot2_dev_receive(&msg) && msg.kind == 0x1500U && msg.dev.id == 2U && msg.len == 1U && msg.data[0] == 0x13U);
	CHECK(!mbot2_dev_receive(&msg));
	answer("02 63 20 05 54 7D 03");
	mbot2_uart_write(1, data, 1);
	CHECK(mbot2_dev_receive(&msg) && mbot2_quad_decode(&msg, &q) && q.offset == -300 && q.white[0] == 0U);
	answer("01 67 07 71 00 00 20 12 04");
	mbot2_uart_write(1, data, 1);
	CHECK(mbot2_dev_receive(&msg) && mbot2_power_decode(&msg, &item, &v));
	CHECK(item == MBOT2_POWER_BATTERY_MV && v == 50000 && !mbot2_ultrasonic_decode(&msg, &v));
	reset(NULL);
	CHECK(mbot2_power_report(&dev, MBOT2_POWER_USB, MBOT2_REPORT_CHANGE, 100U) && sent1("02 67 07 74 01 64 00 00 00 00"));
	for (i = MBOT2_POWER_BATTERY_MV; i <= MBOT2_POWER_EXT_BATTERY_MV; i += 2) {		/* 0x72，0x74 … 0x7E */
		(void) snprintf(hex, sizeof(hex), "02 67 07 %02X 02 64 00 00 00 00", (unsigned) i + 1U);
		CHECK(mbot2_power_report(&dev, (mbot2_power_item_t) i, MBOT2_REPORT_PERIOD, 100U) && sent1(hex));
	}
	for (i = MBOT2_QUAD_REPORT_ALL; i <= MBOT2_QUAD_REPORT_INTENSITY; i++) {			/* 0x7B〜0x7F */
		(void) snprintf(hex, sizeof(hex), "02 63 20 %02X 02 64 00 00 00 00", (unsigned) i);
		CHECK(mbot2_quad_report(&dev, (mbot2_quad_report_t) i, MBOT2_REPORT_PERIOD, 100U) && sent1(hex));
	}
	CHECK(!mbot2_power_report(&dev, (mbot2_power_item_t) 0x72, 1, 100U) && tx_len[1] == 0);
	return 0;
}

int
main(void)
{
	return test_value() | test_parser() | test_shield() | test_servo() | test_quad()
			| test_shield_send() | test_shield_get() | test_sensor() | test_dev();
}
