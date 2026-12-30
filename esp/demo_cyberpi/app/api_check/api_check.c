/*
 *  CyberPi + mBot2 の API（cyberpi_api.h）の確認アプリ。自分のアプリを作るときのひな形にもなる。
 *
 *  USB シリアル（UART0，115200bps）から「名前 数 数 …」を 1 行ずつ受け，同じ名前の API を呼ぶ。
 *  一覧は help で出る（下の COMMANDS がそのまま一覧になる）。
 *  起動したときに行うのは，停止の送信，装置の検出，値の読出しだけで，何も動かさない。
 *
 *  止めるまで回り続ける命令（HOLD の印）は，HOLD_MS の後に必ず停止を送る。タスクが固まったら
 *  RWDT で再起動し，起動時の停止で止まる。サーボは範囲を制限しないので，機構に合った角度を送ること。
 */
#include <kernel.h>
#include <t_syslog.h>
#include "syssvc/serial.h"
#include "kernel_cfg.h"
#include "target_syssvc.h"
#include "api_check.h"
#include "cyberpi_api.h"
#include "demo_restart_esp32.h"

#define PORTID			1
#define PROBE_MS		1000U
#define HOLD_MS			1000U
#define MAX_ARG			8
#define MAX_DEVICE		8

static mbot2_dev_t		sh, us, quad;		/* Shield，超音波，Quad RGB */
static bool				board_ok, imu_ok;
static cyberpi_yaw_t	yaw;

static void
put(const char *s)
{
	uint_t	n = 0U;

	while (s[n] != '\0') {
		n++;
	}
	(void) serial_wri_dat(PORTID, s, n);
}

static void
put_int(int32_t v)
{
	char		buf[13];
	int			i = 12;
	uint32_t	u = (v < 0) ? 0U - (uint32_t) v : (uint32_t) v;

	buf[i] = '\0';
	do {
		buf[--i] = (char) ('0' + u % 10U);
		u /= 10U;
	} while (u != 0U);
	if (v < 0) {
		buf[--i] = '-';
	}
	buf[--i] = ' ';
	put(&buf[i]);
}

/*  読む API の結果を「名前 値 値 …」で出す。ok をそのまま返す */
static bool
show(const char *name, bool ok, const int32_t *v, int n)
{
	int		i;

	put(name);
	for (i = 0; ok && i < n; i++) {
		put_int(v[i]);
	}
	put(ok ? "\n" : " no reply\n");
	return ok;
}

static bool
show_u8(const char *name, bool ok, const uint8_t *v, int n)
{
	int32_t	w[16] = { 0 };
	int		i;

	for (i = 0; ok && i < n; i++) {
		w[i] = v[i];
	}
	return show(name, ok, w, n);
}

static bool
show_u16(const char *name, bool ok, const uint16_t *v, int n)
{
	int32_t	w[16] = { 0 };
	int		i;

	for (i = 0; ok && i < n; i++) {
		w[i] = v[i];
	}
	return show(name, ok, w, n);
}

/* 餌をやりながら待つ */
static void
wait_ms(uint32_t ms)
{
	while (ms > 0U) {
		uint32_t	d = (ms > 100U) ? 100U : ms;

		demo_wdt_feed();
		(void) dly_tsk(d * 1000U);
		ms -= d;
	}
}

static void
stop_all(void)
{
	mbot2_motor_stop(&sh);
	(void) mbot2_dc_power_both(&sh, 0, 0);
}

/* 止めるまで回り続ける命令の後始末 */
static bool
hold(bool sent)
{
	if (sent) {
		wait_ms(HOLD_MS);
		stop_all();
	}
	return sent;
}

/*
 *  mBot2 の値を読む
 */
static bool
cmd_scan(void)
{
	mbot2_found_t	f[MAX_DEVICE];
	uint8_t			ver[8];
	int				n = mbot2_dev_scan(f, MAX_DEVICE, 300U), i;

	put("bus id type subtype / version\n");
	for (i = 0; i < n; i++) {
		put_int(f[i].dev.bus + 1);
		put_int(f[i].dev.id);
		put_int(f[i].kind >> 8);
		put_int(f[i].kind & 0xFFU);
		int		len = mbot2_dev_version(&f[i].dev, ver, (int) sizeof(ver));

		(void) show_u8(" /", len > 0, ver, len);
	}
	return n > 0;
}

static bool
cmd_probe(void)
{
	bool	s = mbot2_shield_probe(&sh, PROBE_MS);
	bool	u = mbot2_ultrasonic_init(&us, PROBE_MS);
	bool	q = mbot2_quad_probe(&quad, PROBE_MS);

	/*  見つかった装置の ID（0: 見つからない） */
	put("id: shield"); put_int(sh.id);
	put(" ultrasonic"); put_int(us.id);
	put(" quad"); put_int(quad.id);
	put("\n");
	return s && u && q;
}

static bool
cmd_motor(void)
{
	int32_t	v[3];
	int		m;
	bool	ok = true;

	put("angle[deg] speed[mrpm] power[m%]\n");
	for (m = MBOT2_EM1; m <= MBOT2_EM2; m++) {
		ok = show((m == MBOT2_EM1) ? "EM1" : "EM2", mbot2_motor_get_angle(&sh, m, &v[0])
					&& mbot2_motor_get_speed(&sh, m, &v[1]) && mbot2_motor_get_power(&sh, m, &v[2]), v, 3) && ok;
	}
	return ok;
}

static bool
cmd_servo_get(void)
{
	int32_t	v[MBOT2_NUM_SERVO], w[MBOT2_NUM_SERVO];
	int		i;
	bool	ok = show("servo_all", mbot2_servo_get_all(&sh, v), v, MBOT2_NUM_SERVO), each = true;

	for (i = 0; i < MBOT2_NUM_SERVO; i++) {
		each = mbot2_servo_get(&sh, i + 1, &w[i]) && each;
	}
	return show("servo_each", each, w, MBOT2_NUM_SERVO) && ok;
}

static bool
cmd_power(void)
{
	int32_t	v = 0;
	uint8_t	b[5];
	bool	ok = true;

#define SHOW1(name, func)	ok = show(name, func(&sh, &v), &v, 1) && ok
	SHOW1("battery_mv", mbot2_battery_mv);
	SHOW1("battery_level", mbot2_battery_level);
	SHOW1("ext_battery_mv", mbot2_ext_battery_mv);
	SHOW1("ext_battery_level", mbot2_ext_battery_level);
	SHOW1("usb", mbot2_usb_state);
	SHOW1("switch", mbot2_switch_state);
	SHOW1("charge", mbot2_charge_state);
	SHOW1("board_type", mbot2_board_type);
#undef SHOW1
	ok = show_u8("power_state", mbot2_power_state(&sh, b), b, 4) && ok;
	return show_u8("power_state_new", mbot2_power_state_new(&sh, b), b, 5) && ok;
}

static bool
cmd_dc_get(void)
{
	int32_t	v[2] = { 0, 0 };

	return show("dc[m%]", mbot2_dc_get_power(&sh, 1, &v[0]) && mbot2_dc_get_power(&sh, 2, &v[1]), v, 2);
}

static bool
cmd_port_get(int port)
{
	int32_t	v = 0;
	bool	high = false, ok;

	ok = mbot2_port_read(&sh, port, &high);
	v = high ? 1 : 0;
	ok = show("digital", ok, &v, 1);
	ok = show("analog[1/1000]", mbot2_port_analog(&sh, port, &v), &v, 1) && ok;
	return show("strip_brightness", mbot2_strip_get_brightness(&sh, port, &v), &v, 1) && ok;
}

static bool
cmd_ultrasonic(void)
{
	int32_t	mm = 0;
	uint8_t	led[MBOT2_ULTRASONIC_LEDS];
	bool	ok = show("distance_mm", mbot2_ultrasonic_mm(&us, &mm), &mm, 1);

	return show_u8("led", mbot2_ultrasonic_led_get(&us, led), led, MBOT2_ULTRASONIC_LEDS) && ok;
}

static bool
cmd_quad(void)
{
	mbot2_quad_t	q;
	uint16_t		w[MBOT2_QUAD_CH], rgb[MBOT2_QUAD_CH][3];
	uint8_t			b[MBOT2_QUAD_CH];
	int32_t			v = 0;
	bool			ok;

	put("order: R2 R1 L1 L2\n");
	ok = mbot2_quad_read(&quad, &q);
	ok = show_u16("all.intensity", ok, q.intensity, MBOT2_QUAD_CH) && ok;
	ok = show_u8("all.white", ok, q.white, MBOT2_QUAD_CH) && ok;
	ok = show("all.offset", ok, &q.offset, 1) && ok;
	ok = show_u8("all.color", ok, q.color, MBOT2_QUAD_CH) && ok;
	ok = show_u16("intensity", mbot2_quad_intensity(&quad, w), w, MBOT2_QUAD_CH) && ok;
	ok = show_u8("white", mbot2_quad_white(&quad, b), b, MBOT2_QUAD_CH) && ok;
	ok = show("offset", mbot2_quad_offset(&quad, &v), &v, 1) && ok;
	ok = show_u8("color", mbot2_quad_color(&quad, b), b, MBOT2_QUAD_CH) && ok;
	ok = show_u16("rgb", mbot2_quad_rgb(&quad, rgb), &rgb[0][0], MBOT2_QUAD_CH * 3) && ok;
	ok = show_u16("evm", mbot2_quad_evm(&quad, w), w, MBOT2_QUAD_CH) && ok;
	return show_u16("reflect", mbot2_quad_reflect(&quad, w), w, MBOT2_QUAD_CH) && ok;
}

/* 自動送信されたものを ms の間受けて出す */
static bool
cmd_listen(uint32_t ms)
{
	static mbot2_msg_t	msg;
	mbot2_quad_t		q;
	mbot2_power_item_t	item;
	int32_t				v;
	SYSTIM				t0, now;
	int					n = 0, i;

	(void) get_tim(&t0);
	do {
		if (mbot2_dev_receive(&msg)) {
			n++;
			put_int(msg.dev.id);
			put_int(msg.kind);
			put_int(msg.cmd);
			put(" :");
			for (i = 0; i < (int) msg.len; i++) {
				put_int(msg.data[i]);
			}
			put("\n");
			if (mbot2_ultrasonic_decode(&msg, &v)) {
				(void) show("  distance_mm", true, &v, 1);
			}
			else if (mbot2_power_decode(&msg, &item, &v)) {
				(void) show("  power", true, &v, 1);
			}
			else if (mbot2_quad_decode(&msg, &q)) {
				(void) show_u16("  intensity", true, q.intensity, MBOT2_QUAD_CH);
			}
		}
		demo_wdt_feed();
		(void) dly_tsk(1000U);
		(void) get_tim(&now);
	} while (now - t0 < (SYSTIM) ms * 1000U);
	put("received"); put_int(n); put("\n");
	return n > 0;
}

/*
 *  CyberPi 本体
 */
static bool
cmd_board(void)
{
	cyberpi_imu_t	imu;
	uint16_t		keys = 0U;
	int32_t			v[3];
	bool			ok;

	ok = board_ok && cyberpi_board_check() && cyberpi_buttons(&keys);
	v[0] = keys;
	ok = show("keys", ok, v, 1);
	ok = show("light", cyberpi_light_read(&v[0]), v, 1) && ok;
	if (!show("acc[mg]", imu_ok && cyberpi_imu_read(&imu), imu.acc, 3)) {
		return false;
	}
	(void) show("gyro[1/100dps]", true, imu.gyro, 3);
	cyberpi_imu_tilt(&imu, &v[0], &v[1]);
	(void) show("roll pitch[1/10deg]", true, v, 2);
	return ok;
}

/* yaw を 0 にして，ms の間に回った角度を出す */
static bool
cmd_yaw(uint32_t ms)
{
	cyberpi_imu_t	imu;
	SYSTIM			t0, last, now;
	int32_t			v;

	if (!imu_ok || !cyberpi_yaw_zero(&yaw)) {
		put("moving or no sensor\n");
		return false;
	}
	(void) get_tim(&t0);
	last = t0;
	do {
		demo_wdt_feed();
		(void) dly_tsk(10000U);
		if (!cyberpi_imu_read(&imu)) {
			return false;
		}
		(void) get_tim(&now);
		cyberpi_yaw_update(&yaw, &imu, (uint32_t) (now - last));
		last = now;
	} while (now - t0 < (SYSTIM) ms * 1000U);
	v = cyberpi_yaw_ddeg(&yaw);
	return show("yaw[1/10deg]", true, &v, 1);
}

static bool
cmd_tone(int32_t hz, int32_t ms, int32_t volume)
{
	int8_t		b[CYBERPI_AUDIO_BLOCK];
	uint32_t	phase = 0U, step;
	int32_t		n;
	int			i;
	bool		ok;

	if (hz < 50 || hz > 4000 || ms < 1 || ms > 3000 || volume < 0 || volume > 127) {
		return false;
	}
	step = audio_step((uint32_t) hz, CYBERPI_AUDIO_RATE);
	ok = cyberpi_spk_start() && cyberpi_amp(true);
	for (n = ms * (int32_t) (CYBERPI_AUDIO_RATE / 1000U); ok && n > 0; n -= CYBERPI_AUDIO_BLOCK) {
		for (i = 0; i < CYBERPI_AUDIO_BLOCK; i++) {
			b[i] = (int8_t) (audio_sin((uint16_t) (phase >> 16)) * volume / 32767);
			phase += step;
		}
		ok = cyberpi_spk_write(b);
		demo_wdt_feed();
	}
	(void) cyberpi_amp(false);
	cyberpi_spk_stop();
	return ok;
}

static bool
cmd_mic(void)
{
	static int16_t	s[CYBERPI_AUDIO_BLOCK * 32];
	int32_t			v[2];
	int				i;
	bool			ok = cyberpi_mic_start(false);

	cyberpi_mic_flush();
	for (i = 0; ok && i < 32; i++) {
		ok = cyberpi_mic_read(&s[i * CYBERPI_AUDIO_BLOCK], NULL);
	}
	cyberpi_mic_stop();
	v[0] = ok ? audio_rms(s, CYBERPI_AUDIO_BLOCK * 32) : 0;
	v[1] = ok ? audio_peak(s, CYBERPI_AUDIO_BLOCK * 32) : 0;
	return show("mic rms peak", ok, v, 2);
}

static bool
cmd_info(void)
{
	bool	ok = cmd_board();

	ok = cmd_scan() && ok;
	ok = cmd_probe() && ok;
	ok = cmd_motor() && ok;
	ok = cmd_servo_get() && ok;
	ok = cmd_power() && ok;
	ok = cmd_ultrasonic() && ok;
	return cmd_quad() && ok;
}

/* 数の並びを，配列で受ける API の型に直す */
static bool
servo4(const int32_t *a, bool (*func)(const mbot2_dev_t *, const int *))
{
	int		v[MBOT2_NUM_SERVO], i;

	for (i = 0; i < MBOT2_NUM_SERVO; i++) {
		v[i] = (int) a[i];
	}
	return func(&sh, v);
}

static bool
us_led(const int32_t *a, bool add)
{
	uint8_t	set[MBOT2_ULTRASONIC_LEDS];
	int8_t	diff[MBOT2_ULTRASONIC_LEDS];
	int		i;

	for (i = 0; i < MBOT2_ULTRASONIC_LEDS; i++) {
		if (a[i] < -100 || a[i] > 100) {
			return false;
		}
		set[i] = (uint8_t) a[i];
		diff[i] = (int8_t) a[i];
	}
	return add ? mbot2_ultrasonic_led_add(&us, diff) : mbot2_ultrasonic_led_set(&us, set);
}

static bool
strip_block(const int32_t *a, int n)
{
	uint8_t	b[MAX_ARG];
	int		i;

	for (i = 1; i < n; i++) {
		if (a[i] < 0 || a[i] > 127) {
			return false;
		}
		b[i - 1] = (uint8_t) a[i];
	}
	return mbot2_strip_block(&sh, (int) a[0], b, n - 1);
}

#define U8(v)	((uint8_t) (((v) < 0) ? 0 : ((v) > 255) ? 255 : (v)))
#define MS(v)	((uint32_t) (v))		/* 負の値は大きな数になり，API が範囲外として断る */
#define I(k)	((int) a[k])
#define HOLD(e)	hold(e)

/*  X(名前, 引数の数（負: 1 個以上で可変）, 引数の説明, 呼出し) */
#define COMMANDS(X) \
	X("info", 0, "", cmd_info()) \
	X("scan", 0, "", cmd_scan()) \
	X("probe", 0, "", cmd_probe()) \
	X("stop", 0, "", (stop_all(), true)) \
	X("forward", 4, "rpm ms acc dec", mbot2_forward(&sh, I(0), MS(a[1]), MS(a[2]), MS(a[3]))) \
	X("backward", 4, "rpm ms acc dec", mbot2_backward(&sh, I(0), MS(a[1]), MS(a[2]), MS(a[3]))) \
	X("turn_left", 4, "rpm ms acc dec", mbot2_turn_left(&sh, I(0), MS(a[1]), MS(a[2]), MS(a[3]))) \
	X("turn_right", 4, "rpm ms acc dec", mbot2_turn_right(&sh, I(0), MS(a[1]), MS(a[2]), MS(a[3]))) \
	X("drive", 5, "left right ms acc dec", mbot2_drive_ramp(&sh, I(0), I(1), MS(a[2]), MS(a[3]), MS(a[4]))) \
	X("straight", 4, "wheel_deg ms acc dec", mbot2_straight(&sh, I(0), MS(a[1]), MS(a[2]), MS(a[3]))) \
	X("turn", 4, "wheel_deg ms acc dec", mbot2_turn(&sh, I(0), MS(a[1]), MS(a[2]), MS(a[3]))) \
	X("drive_stop", 1, "dec", mbot2_drive_stop(&sh, MS(a[0]))) \
	X("motor", 0, "", cmd_motor()) \
	X("motor_speed", 2, "1|2 rpm (HOLD)", HOLD(mbot2_motor_speed(&sh, I(0), I(1)))) \
	X("motor_power", 2, "1|2 percent (HOLD)", HOLD(mbot2_motor_power(&sh, I(0), I(1)))) \
	X("motor_power_both", 2, "em1 em2 (HOLD)", HOLD(mbot2_motor_power_both(&sh, I(0), I(1)))) \
	X("motor_turn", 5, "1|2 deg ms acc dec", mbot2_motor_turn(&sh, I(0), I(1), MS(a[2]), MS(a[3]), MS(a[4]))) \
	X("motor_release", 1, "1|2", mbot2_motor_release(&sh, I(0))) \
	X("motor_lock", 2, "1|2 0|1", mbot2_motor_lock(&sh, I(0), a[1] != 0)) \
	X("motor_lock_power", 2, "1|2 0..127", mbot2_motor_lock_power(&sh, I(0), I(1))) \
	X("motor_reset", 1, "1|2", mbot2_motor_reset_angle(&sh, I(0))) \
	X("dc", 0, "", cmd_dc_get()) \
	X("dc_power", 2, "1|2 percent (HOLD)", HOLD(mbot2_dc_power(&sh, I(0), I(1)))) \
	X("dc_power_both", 2, "m1 m2 (HOLD)", HOLD(mbot2_dc_power_both(&sh, I(0), I(1)))) \
	X("dc_power_add", 2, "1|2 diff (HOLD)", HOLD(mbot2_dc_power_add(&sh, I(0), I(1)))) \
	X("dc_stop", 1, "1|2", mbot2_dc_stop(&sh, I(0))) \
	X("servo", 0, "", cmd_servo_get()) \
	X("servo_set", 2, "1..4 deg", mbot2_servo_set(&sh, I(0), I(1))) \
	X("servo_set_all", 4, "s1 s2 s3 s4", servo4(a, mbot2_servo_set_all)) \
	X("servo_add", 2, "1..4 diff", mbot2_servo_add(&sh, I(0), I(1))) \
	X("servo_add_all", 4, "s1 s2 s3 s4", servo4(a, mbot2_servo_add_all)) \
	X("servo_release", 1, "1..4", mbot2_servo_release(&sh, I(0))) \
	X("servo_pulse", 2, "1..4 width", mbot2_servo_pulse(&sh, I(0), I(1))) \
	X("port", 1, "1|2", cmd_port_get(I(0))) \
	X("port_write", 2, "1|2 0|1", mbot2_port_write(&sh, I(0), a[1] != 0)) \
	X("port_pwm", 3, "1|2 duty hz", mbot2_port_pwm(&sh, I(0), I(1), I(2))) \
	X("strip_set", 5, "1|2 led r g b", mbot2_strip_set(&sh, I(0), I(1), U8(a[2]), U8(a[3]), U8(a[4]))) \
	X("strip_off", 1, "1|2", mbot2_strip_off(&sh, I(0))) \
	X("strip_set_color", 4, "1|2 led 0|1|2 val", mbot2_strip_set_color(&sh, I(0), I(1), (mbot2_color_t) a[2], U8(a[3]))) \
	X("strip_add_color", 4, "1|2 led 0|1|2 diff", mbot2_strip_add_color(&sh, I(0), I(1), (mbot2_color_t) a[2], I(3))) \
	X("strip_mode", 2, "1|2 0|3|4", mbot2_strip_mode(&sh, I(0), (mbot2_strip_mode_t) a[1])) \
	X("strip_block", -1, "1|2 data...", strip_block(a, n)) \
	X("strip_brightness", 2, "1|2 percent", mbot2_strip_brightness(&sh, I(0), I(1))) \
	X("strip_add_brightness", 2, "1|2 diff", mbot2_strip_add_brightness(&sh, I(0), I(1))) \
	X("strip_move", 3, "1|2 step cycle", mbot2_strip_move(&sh, I(0), I(1), I(2))) \
	X("power", 0, "", cmd_power()) \
	X("power_report", 3, "item mode ms", mbot2_power_report(&sh, (mbot2_power_item_t) a[0], I(1), MS(a[2]))) \
	X("ultrasonic", 0, "", cmd_ultrasonic()) \
	X("ultrasonic_led", 8, "0..100 x8", us_led(a, false)) \
	X("ultrasonic_led_add", 8, "-100..100 x8", us_led(a, true)) \
	X("ultrasonic_report", 2, "mode ms", mbot2_ultrasonic_report(&us, I(0), MS(a[1]))) \
	X("quad", 0, "", cmd_quad()) \
	X("quad_report", 3, "item mode ms", mbot2_quad_report(&quad, (mbot2_quad_report_t) a[0], I(1), MS(a[2]))) \
	X("quad_light", 1, "0..127", mbot2_quad_light_color(&quad, I(0))) \
	X("quad_rgb_light", 1, "0..127", mbot2_quad_rgb_color(&quad, I(0))) \
	X("quad_calibrate_on_white_paper", 0, "", mbot2_quad_calibrate(&quad)) \
	X("quad_study_changes_setting", 0, "", mbot2_quad_study(&quad)) \
	X("listen", 1, "ms", cmd_listen(MS((a[0] > 0 && a[0] <= 60000) ? a[0] : 1000))) \
	X("dev_reset", 1, "0=shield 1=ultrasonic 2=quad", mbot2_dev_reset(device(a[0]))) \
	X("dev_test", 1, "0|1|2", cmd_dev_test(device(a[0]))) \
	X("dev_led", 4, "0|1|2 r g b", mbot2_dev_led(device(a[0]), U8(a[1]), U8(a[2]), U8(a[3]))) \
	X("dev_ack", 2, "0|1|2 mode", mbot2_dev_ack(device(a[0]), I(1))) \
	X("dev_handshake", 1, "0|1|2", mbot2_dev_handshake(device(a[0]))) \
	X("board", 0, "", cmd_board()) \
	X("yaw", 1, "ms", cmd_yaw(MS((a[0] > 0 && a[0] <= 60000) ? a[0] : 1000))) \
	X("led", 4, "0..4 r g b", cyberpi_led(I(0), U8(a[1]), U8(a[2]), U8(a[3]))) \
	X("lcd_fill", 1, "rgb565", cyberpi_lcd_fill(0, 0, CYBERPI_LCD_W, CYBERPI_LCD_H, (uint16_t) a[0])) \
	X("tone", 3, "hz ms 0..127", cmd_tone(a[0], a[1], a[2])) \
	X("mic", 0, "", cmd_mic())

static const mbot2_dev_t *
device(int32_t k)
{
	return (k == 1) ? &us : (k == 2) ? &quad : &sh;
}

static bool
cmd_dev_test(const mbot2_dev_t *dev)
{
	static const uint8_t	data[5] = { 1U, 2U, 3U, 4U, 5U };
	uint8_t					reply[5];

	return show_u8("reply", mbot2_dev_test(dev, data, reply), reply, 5);
}

/* 先頭の語が name なら，その次の位置を返す */
static const char *
match(const char *line, const char *name)
{
	while (*name != '\0' && *line == *name) {
		line++;
		name++;
	}
	return (*name == '\0' && (*line == '\0' || *line == ' ')) ? line : NULL;
}

/* 空白で区切られた 10 進数を読む。戻り値は個数（負: 数でないものがある，多すぎる） */
static int
parse(const char *p, int32_t a[MAX_ARG])
{
	int		n = 0, digits;
	bool	neg;

	for (;;) {
		while (*p == ' ') {
			p++;
		}
		if (*p == '\0') {
			return n;
		}
		if (n == MAX_ARG) {
			return -1;
		}
		neg = *p == '-';
		p += neg ? 1 : 0;
		a[n] = 0;
		for (digits = 0; *p >= '0' && *p <= '9' && digits < 8; digits++) {
			a[n] = a[n] * 10 + (*p++ - '0');
		}
		if (digits == 0 || (*p != ' ' && *p != '\0')) {
			return -1;
		}
		a[n] = neg ? -a[n] : a[n];
		n++;
	}
}

static void
execute(const char *line)
{
	const char	*p;
	int32_t		a[MAX_ARG] = { 0 };
	int			n;

	if (match(line, "help") != NULL) {
#define X(name, num, args, call)	put(name " " args "\n"); demo_wdt_feed(); (void) dly_tsk(5000U);
		COMMANDS(X)
#undef X
		return;
	}
#define X(name, num, args, call) \
	if ((p = match(line, name)) != NULL) { \
		n = parse(p, a); \
		if (n < 0 || ((num) >= 0 ? n != (num) : n < 2)) { \
			put("usage: " name " " args "\n"); \
			return; \
		} \
		put((call) ? "ok\n" : "NG\n"); \
		return; \
	}
	COMMANDS(X)
#undef X
	put("unknown command. type help\nNG\n");
}

void
api_task(EXINF exinf)
{
	static char		line[96];
	T_SERIAL_RPOR	rpor;
	uint_t			n = 0U;
	uint8_t			id;
	char			c;

	(void) exinf;
	demo_wdt_start(DEMO_WDT_TIMEOUT_MS);
	sh.bus = us.bus = quad.bus = -1;
	mbot2_uart_init();
	mbot2_motor_stop(&sh);				/* 前の指令で回っているかもしれない */
	(void) serial_opn_por(PORTID);		/* ログタスクが先に開いていれば E_OBJ でよい */
	(void) serial_ctl_por(PORTID, IOCTL_CRLF | IOCTL_FCSND);
	put("CyberPi API check: ");
	put(demo_reset_reason_str());
	put("\n");

	cyberpi_port_init();
	board_ok = cyberpi_board_init() && cyberpi_lcd_init()
				&& cyberpi_lcd_text(1, 0, "CyberPi API check    ""serial 115200: help  ", 21, 2, 0xFFFFU, 0x0000U);
	cyberpi_light_init();
	cyberpi_yaw_init(&yaw);
	imu_ok = cyberpi_imu_init(&id);
	put(cmd_info() ? "info ok\n" : "info NG\n");

	for (;;) {
		demo_wdt_feed();
		while (serial_ref_por(PORTID, &rpor) == E_OK && rpor.reacnt > 0U
				&& serial_rea_dat(PORTID, &c, 1U) == 1) {
			if (c == '\r' || c == '\n') {
				line[n] = '\0';
				if (n > 0U) {
					execute(line);
				}
				n = 0U;
			}
			else if (n < sizeof(line) - 1U) {
				line[n++] = c;
			}
		}
		(void) dly_tsk(5000U);
	}
}
