/*
 *  mBot2 Shield のドライバ。説明は mbot2_shield.h。
 *  命令の番号と引数の型は docs/CyberPi_mBot2_Shield_protocol.md §8。
 */
#include <stddef.h>
#include "mbot2_shield.h"
#include "mbot2_uart.h"

#define ID_ALL		0xFFU
#define KIND		MBOT2_KIND_SHIELD

static bool
in(int v, int min, int max)
{
	return v >= min && v <= max;
}

static bool
is_speed(int rpm)
{
	return in(rpm, -MBOT2_SPEED_MAX, MBOT2_SPEED_MAX);
}

static bool
is_power(int percent)
{
	return in(percent, -MBOT2_POWER_MAX, MBOT2_POWER_MAX);
}

/* ms = 0 は「止めるまで」の意味かもしれないので受けない */
static bool
is_time(uint32_t ms, uint32_t acc, uint32_t dec)
{
	return ms > 0U && ms <= MBOT2_DRIVE_MS_MAX && acc <= MBOT2_RAMP_MS_MAX && dec <= MBOT2_RAMP_MS_MAX;
}

bool
mbot2_shield_probe(mbot2_dev_t *sh, uint32_t timeout_ms)
{
	return mbot2_dev_probe(sh, KIND, timeout_ms);
}

/*
 *  車輪
 */
bool
mbot2_drive_ramp(const mbot2_dev_t *sh, int left_rpm, int right_rpm, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return is_speed(left_rpm) && is_speed(right_rpm) && is_time(ms, acc, dec)
			&& mbot2_dev_send(sh, KIND, 0x05U, "fflSS", left_rpm, right_rpm, (int) ms, (int) acc, (int) dec);
}

bool
mbot2_drive(const mbot2_dev_t *sh, int left_rpm, int right_rpm, uint32_t ms)
{
	return mbot2_drive_ramp(sh, left_rpm, right_rpm, ms, 0U, 0U);
}

static bool
run(const mbot2_dev_t *sh, uint8_t cmd, int rpm, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return is_speed(rpm) && is_time(ms, acc, dec)
			&& mbot2_dev_send(sh, KIND, cmd, "flSS", rpm, (int) ms, (int) acc, (int) dec);
}

bool
mbot2_forward(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return run(sh, 0x01U, rpm, ms, acc, dec);
}

bool
mbot2_backward(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return run(sh, 0x02U, rpm, ms, acc, dec);
}

bool
mbot2_turn_left(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return run(sh, 0x03U, rpm, ms, acc, dec);
}

bool
mbot2_turn_right(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return run(sh, 0x04U, rpm, ms, acc, dec);
}

static bool
move(const mbot2_dev_t *sh, uint8_t cmd, int wheel_deg, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return in(wheel_deg, -MBOT2_ANGLE_MAX, MBOT2_ANGLE_MAX) && is_time(ms, acc, dec)
			&& mbot2_dev_send(sh, KIND, cmd, "llSS", wheel_deg, (int) ms, (int) acc, (int) dec);
}

bool
mbot2_straight(const mbot2_dev_t *sh, int wheel_deg, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return move(sh, 0x06U, wheel_deg, ms, acc, dec);
}

bool
mbot2_turn(const mbot2_dev_t *sh, int wheel_deg, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return move(sh, 0x07U, wheel_deg, ms, acc, dec);
}

bool
mbot2_drive_stop(const mbot2_dev_t *sh, uint32_t dec)
{
	return dec <= MBOT2_RAMP_MS_MAX && mbot2_dev_send(sh, KIND, 0x09U, "S", (int) dec);
}

void
mbot2_motor_stop(const mbot2_dev_t *sh)
{
	mbot2_dev_t	to = *sh;
	int			bus;

	for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
		if (sh->bus < 0) {
			to.bus = bus;
			to.id = ID_ALL;
		}
		else if (bus != sh->bus) {
			continue;
		}
		(void) mbot2_drive_stop(&to, 0U);
		(void) mbot2_motor_power_both(&to, 0, 0);
	}
}

/*
 *  エンコーダモータ
 */
static bool
is_motor(int motor)
{
	return in(motor, MBOT2_EM1, MBOT2_EM2);
}

bool
mbot2_motor_power(const mbot2_dev_t *sh, int motor, int percent)
{
	return is_motor(motor) && is_power(percent) && mbot2_dev_send(sh, KIND, 0x11U, "Bf", motor, percent);
}

bool
mbot2_motor_power_both(const mbot2_dev_t *sh, int em1, int em2)
{
	return is_power(em1) && is_power(em2) && mbot2_dev_send(sh, KIND, 0x12U, "ff", em1, em2);
}

bool
mbot2_motor_speed(const mbot2_dev_t *sh, int motor, int rpm)
{
	return is_motor(motor) && is_speed(rpm) && mbot2_dev_send(sh, KIND, 0x13U, "Bf", motor, rpm);
}

bool
mbot2_motor_turn(const mbot2_dev_t *sh, int motor, int deg, uint32_t ms, uint32_t acc, uint32_t dec)
{
	return is_motor(motor) && in(deg, -MBOT2_ANGLE_MAX, MBOT2_ANGLE_MAX) && is_time(ms, acc, dec)
			&& mbot2_dev_send(sh, KIND, 0x14U, "BllSS", motor, deg, (int) ms, (int) acc, (int) dec);
}

bool
mbot2_motor_release(const mbot2_dev_t *sh, int motor)
{
	return is_motor(motor) && mbot2_dev_send(sh, KIND, 0x15U, "B", motor);
}

bool
mbot2_motor_lock(const mbot2_dev_t *sh, int motor, bool on)
{
	return is_motor(motor) && mbot2_dev_send(sh, KIND, 0x16U, "BB", motor, on ? 1 : 0);
}

bool
mbot2_motor_reset_angle(const mbot2_dev_t *sh, int motor)
{
	return is_motor(motor) && mbot2_dev_send(sh, KIND, 0x17U, "B", motor);
}

bool
mbot2_motor_lock_power(const mbot2_dev_t *sh, int motor, int power)
{
	return is_motor(motor) && in(power, 0, 127) && mbot2_dev_send(sh, KIND, 0x18U, "BB", motor, power);
}

/*
 *  番号を付けて問い合わせる。応答は [番号] [n バイトの値]。要求の番号は 1 始まりだが，
 *  応答の番号は命令によって 0 始まりか 1 始まりなので，どちらかを rep_lo〜rep_hi で受ける。
 */
static bool
get_indexed(const mbot2_dev_t *sh, uint8_t cmd, int idx, int rep_lo, int rep_hi, int n, uint32_t *val)
{
	const uint8_t	*d = mbot2_dev_query(sh, KIND, cmd, 1 + n, "B", idx);

	if (d == NULL || !in(d[0], rep_lo, rep_hi)) {
		return false;
	}
	*val = neurons_get(d + 1, n);
	return true;
}

/* 角度と速度の応答は 0 始まり（実機で確認） */
bool
mbot2_motor_get_angle(const mbot2_dev_t *sh, int motor, int32_t *deg)
{
	uint32_t	v;

	if (!is_motor(motor) || !get_indexed(sh, 0x1AU, motor, motor - 1, motor - 1, 5, &v)) {
		return false;
	}
	*deg = (int32_t) v;
	return true;
}

bool
mbot2_motor_get_speed(const mbot2_dev_t *sh, int motor, int32_t *milli_rpm)
{
	uint32_t	v;

	if (!is_motor(motor) || !get_indexed(sh, 0x1BU, motor, motor - 1, motor - 1, 5, &v)) {
		return false;
	}
	*milli_rpm = neurons_float_to_milli(v);
	return true;
}

/* 出力の応答は 1 始まり（実機で確認） */
bool
mbot2_motor_get_power(const mbot2_dev_t *sh, int motor, int32_t *milli_percent)
{
	uint32_t	v;

	if (!is_motor(motor) || !get_indexed(sh, 0x1CU, motor, motor, motor, 5, &v)) {
		return false;
	}
	*milli_percent = neurons_float_to_milli(v);
	return true;
}

/*
 *  DC モータ
 */
bool
mbot2_dc_stop(const mbot2_dev_t *sh, int motor)
{
	return in(motor, 1, 2) && mbot2_dev_send(sh, KIND, 0x41U, "B", motor);
}

bool
mbot2_dc_power(const mbot2_dev_t *sh, int motor, int percent)
{
	return in(motor, 1, 2) && is_power(percent) && mbot2_dev_send(sh, KIND, 0x42U, "Bf", motor, percent);
}

bool
mbot2_dc_power_both(const mbot2_dev_t *sh, int m1, int m2)
{
	return is_power(m1) && is_power(m2) && mbot2_dev_send(sh, KIND, 0x43U, "ff", m1, m2);
}

bool
mbot2_dc_power_add(const mbot2_dev_t *sh, int motor, int diff)
{
	return in(motor, 1, 2) && in(diff, -2 * MBOT2_POWER_MAX, 2 * MBOT2_POWER_MAX)
			&& mbot2_dev_send(sh, KIND, 0x44U, "Bf", motor, diff);
}

/* ここから下で，番号が 0 始まりか 1 始まりか確かめていない応答は，両方を受ける */
bool
mbot2_dc_get_power(const mbot2_dev_t *sh, int motor, int32_t *milli_percent)
{
	uint32_t	v;

	if (!in(motor, 1, 2) || !get_indexed(sh, 0x48U, motor, motor - 1, motor, 5, &v)) {
		return false;
	}
	*milli_percent = neurons_float_to_milli(v);
	return true;
}

/*
 *  サーボ
 */
static bool
is_servo(int port)
{
	return in(port, 1, MBOT2_NUM_SERVO);
}

bool
mbot2_servo_set(const mbot2_dev_t *sh, int port, int deg)
{
	return is_servo(port) && in(deg, 0, MBOT2_SERVO_MAX) && mbot2_dev_send(sh, KIND, 0x51U, "BS", port, deg);
}

bool
mbot2_servo_set_all(const mbot2_dev_t *sh, const int deg[MBOT2_NUM_SERVO])
{
	int		i;

	for (i = 0; i < MBOT2_NUM_SERVO; i++) {
		if (!in(deg[i], 0, MBOT2_SERVO_MAX)) {
			return false;
		}
	}
	return mbot2_dev_send(sh, KIND, 0x52U, "SSSS", deg[0], deg[1], deg[2], deg[3]);
}

bool
mbot2_servo_add(const mbot2_dev_t *sh, int port, int diff)
{
	return is_servo(port) && in(diff, -MBOT2_SERVO_MAX, MBOT2_SERVO_MAX)
			&& mbot2_dev_send(sh, KIND, 0x53U, "Bs", port, diff);
}

bool
mbot2_servo_add_all(const mbot2_dev_t *sh, const int diff[MBOT2_NUM_SERVO])
{
	int		i;

	for (i = 0; i < MBOT2_NUM_SERVO; i++) {
		if (!in(diff[i], -MBOT2_SERVO_MAX, MBOT2_SERVO_MAX)) {
			return false;
		}
	}
	return mbot2_dev_send(sh, KIND, 0x54U, "ssss", diff[0], diff[1], diff[2], diff[3]);
}

bool
mbot2_servo_release(const mbot2_dev_t *sh, int port)
{
	return is_servo(port) && mbot2_dev_send(sh, KIND, 0x55U, "B", port);
}

bool
mbot2_servo_pulse(const mbot2_dev_t *sh, int port, int width)
{
	return is_servo(port) && in(width, 0, 16383) && mbot2_dev_send(sh, KIND, 0x56U, "BS", port, width);
}

/* 応答の番号は 1 始まり（実機で確認） */
bool
mbot2_servo_get(const mbot2_dev_t *sh, int port, int32_t *deg)
{
	uint32_t	v;

	if (!is_servo(port) || !get_indexed(sh, 0x5AU, port, port, port, 2, &v)) {
		return false;
	}
	*deg = (int32_t) v;
	return true;
}

bool
mbot2_servo_get_all(const mbot2_dev_t *sh, int32_t deg[MBOT2_NUM_SERVO])
{
	const uint8_t	*d = mbot2_dev_query(sh, KIND, 0x5BU, 2 * MBOT2_NUM_SERVO, "");
	int				i;

	for (i = 0; d != NULL && i < MBOT2_NUM_SERVO; i++) {
		deg[i] = (int32_t) neurons_get(d + 2 * i, 2);
	}
	return d != NULL;
}

/*
 *  多機能ポート
 */
static bool
is_port(int port)
{
	return in(port, 1, MBOT2_NUM_PORT);
}

bool
mbot2_port_write(const mbot2_dev_t *sh, int port, bool high)
{
	return is_port(port) && mbot2_dev_send(sh, KIND, 0x31U, "BB", port, high ? 1 : 0);
}

bool
mbot2_port_read(const mbot2_dev_t *sh, int port, bool *high)
{
	uint32_t	v;

	if (!is_port(port) || !get_indexed(sh, 0x32U, port, port - 1, port, 1, &v)) {
		return false;
	}
	*high = v != 0U;
	return true;
}

bool
mbot2_port_analog(const mbot2_dev_t *sh, int port, int32_t *milli)
{
	uint32_t	v;

	if (!is_port(port) || !get_indexed(sh, 0x33U, port, port - 1, port, 5, &v)) {
		return false;
	}
	*milli = neurons_float_to_milli(v);
	return true;
}

bool
mbot2_port_pwm(const mbot2_dev_t *sh, int port, int duty, int hz)
{
	return is_port(port) && in(duty, 0, 100) && in(hz, 0, 2000)
			&& mbot2_dev_send(sh, KIND, 0x34U, "BBS", port, duty, hz);
}

/*
 *  LED テープ
 */
static bool
is_led(int port, int led)
{
	return is_port(port) && in(led, 0, 127);
}

bool
mbot2_strip_set(const mbot2_dev_t *sh, int port, int led, uint8_t r, uint8_t g, uint8_t b)
{
	return is_led(port, led) && mbot2_dev_send(sh, KIND, 0x61U, "BBSSS", port, led, r, g, b);
}

bool
mbot2_strip_off(const mbot2_dev_t *sh, int port)
{
	return is_port(port) && mbot2_dev_send(sh, KIND, 0x62U, "B", port);
}

/* 赤・緑・青の命令は番号が続いている（設定 0x63〜0x65，増減 0x66〜0x68） */
bool
mbot2_strip_set_color(const mbot2_dev_t *sh, int port, int led, mbot2_color_t c, uint8_t val)
{
	return is_led(port, led) && in((int) c, MBOT2_RED, MBOT2_BLUE)
			&& mbot2_dev_send(sh, KIND, (uint8_t) (0x63U + (uint32_t) c), "BBS", port, led, val);
}

bool
mbot2_strip_add_color(const mbot2_dev_t *sh, int port, int led, mbot2_color_t c, int diff)
{
	return is_led(port, led) && in((int) c, MBOT2_RED, MBOT2_BLUE) && in(diff, -255, 255)
			&& mbot2_dev_send(sh, KIND, (uint8_t) (0x66U + (uint32_t) c), "BBs", port, led, diff);
}

bool
mbot2_strip_mode(const mbot2_dev_t *sh, int port, mbot2_strip_mode_t mode)
{
	return is_port(port)
			&& (mode == MBOT2_STRIP_STATIC || mode == MBOT2_STRIP_MARQUEE || mode == MBOT2_STRIP_BREATHE)
			&& mbot2_dev_send(sh, KIND, 0x69U, "BB", port, (int) mode);
}

bool
mbot2_strip_block(const mbot2_dev_t *sh, int port, const uint8_t *data, int len)
{
	int		i;

	/*  最上位ビットの立った値はフレームの先頭・終わりと区別できない */
	for (i = 0; i < len; i++) {
		if (data[i] > 0x7FU) {
			return false;
		}
	}
	return is_port(port) && in(len, 1, 127) && mbot2_dev_send(sh, KIND, 0x6AU, "BR", port, data, len);
}

bool
mbot2_strip_brightness(const mbot2_dev_t *sh, int port, int percent)
{
	return is_port(port) && in(percent, 0, 100) && mbot2_dev_send(sh, KIND, 0x6BU, "BB", port, percent);
}

bool
mbot2_strip_add_brightness(const mbot2_dev_t *sh, int port, int diff)
{
	return is_port(port) && in(diff, -100, 100) && mbot2_dev_send(sh, KIND, 0x6CU, "Bb", port, diff);
}

bool
mbot2_strip_get_brightness(const mbot2_dev_t *sh, int port, int32_t *percent)
{
	uint32_t	v;

	if (!is_port(port) || !get_indexed(sh, 0x6DU, port, port - 1, port, 1, &v)) {
		return false;
	}
	*percent = (int32_t) v;
	return true;
}

bool
mbot2_strip_move(const mbot2_dev_t *sh, int port, int step, int cycle)
{
	return is_port(port) && in(step, -128, 127) && in(cycle, 0, 127)
			&& mbot2_dev_send(sh, KIND, 0x6EU, "BbB", port, step, cycle);
}

/*
 *  電源と基板
 */
static bool
get_milli(const mbot2_dev_t *sh, uint8_t cmd, int32_t *milli)
{
	const uint8_t	*d = mbot2_dev_query(sh, KIND, cmd, 5, "");

	if (d != NULL) {
		*milli = neurons_float_to_milli(neurons_get(d, 5));
	}
	return d != NULL;
}

static bool
get_byte(const mbot2_dev_t *sh, uint8_t cmd, int32_t *val)
{
	const uint8_t	*d = mbot2_dev_query(sh, KIND, cmd, 1, "");

	if (d != NULL) {
		*val = d[0];
	}
	return d != NULL;
}

static bool
get_bytes(const mbot2_dev_t *sh, uint8_t cmd, uint8_t *val, int n)
{
	const uint8_t	*d = mbot2_dev_query(sh, KIND, cmd, n, "");
	int				i;

	for (i = 0; d != NULL && i < n; i++) {
		val[i] = d[i];
	}
	return d != NULL;
}

bool
mbot2_battery_mv(const mbot2_dev_t *sh, int32_t *mv)
{
	return get_milli(sh, MBOT2_POWER_BATTERY_MV, mv);
}

bool
mbot2_ext_battery_mv(const mbot2_dev_t *sh, int32_t *mv)
{
	return get_milli(sh, MBOT2_POWER_EXT_BATTERY_MV, mv);
}

bool
mbot2_battery_level(const mbot2_dev_t *sh, int32_t *level)
{
	return get_byte(sh, MBOT2_POWER_BATTERY_LEVEL, level);
}

bool
mbot2_ext_battery_level(const mbot2_dev_t *sh, int32_t *level)
{
	return get_byte(sh, 0x7FU, level);
}

bool
mbot2_usb_state(const mbot2_dev_t *sh, int32_t *state)
{
	return get_byte(sh, MBOT2_POWER_USB, state);
}

bool
mbot2_switch_state(const mbot2_dev_t *sh, int32_t *state)
{
	return get_byte(sh, MBOT2_POWER_SWITCH, state);
}

bool
mbot2_charge_state(const mbot2_dev_t *sh, int32_t *state)
{
	return get_byte(sh, MBOT2_POWER_CHARGE, state);
}

bool
mbot2_power_state(const mbot2_dev_t *sh, uint8_t state[4])
{
	return get_bytes(sh, MBOT2_POWER_STATE, state, 4);
}

bool
mbot2_power_state_new(const mbot2_dev_t *sh, uint8_t state[5])
{
	return get_bytes(sh, 0x0FU, state, 5);
}

bool
mbot2_board_type(const mbot2_dev_t *sh, int32_t *type)
{
	return get_byte(sh, 0x0EU, type);
}

bool
mbot2_power_report(const mbot2_dev_t *sh, mbot2_power_item_t item, int mode, uint32_t period_ms)
{
	/*  設定の命令は，読む命令の次の番号 */
	return in((int) item, MBOT2_POWER_BATTERY_MV, MBOT2_POWER_EXT_BATTERY_MV) && ((int) item & 1) != 0
			&& mbot2_dev_report(sh, KIND, (uint8_t) ((uint32_t) item + 1U), mode, period_ms);
}

bool
mbot2_power_decode(const mbot2_msg_t *msg, mbot2_power_item_t *item, int32_t *val)
{
	if (msg->kind != KIND) {
		return false;
	}
	switch (msg->cmd) {
	case MBOT2_POWER_BATTERY_MV:
	case MBOT2_POWER_EXT_BATTERY_MV:
		if (msg->len != 5U) {
			return false;
		}
		*val = neurons_float_to_milli(neurons_get(msg->data, 5));
		break;
	case MBOT2_POWER_USB:
	case MBOT2_POWER_SWITCH:
	case MBOT2_POWER_CHARGE:
	case MBOT2_POWER_BATTERY_LEVEL:
		if (msg->len != 1U) {
			return false;
		}
		*val = msg->data[0];
		break;
	default:
		return false;
	}
	*item = (mbot2_power_item_t) msg->cmd;
	return true;
}
