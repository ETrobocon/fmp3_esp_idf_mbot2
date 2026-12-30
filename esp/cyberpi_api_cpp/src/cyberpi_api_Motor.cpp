/*
 *  モータ。説明は Motor.h。
 *
 *  Shield の正の向きは，EM1・EM2 とも車輪の側から見て反時計回りである（EM1＝左は前進，EM2＝右は後進）。
 */
#include "Motor.h"
#include "internal.h"

using namespace cyberpi_api;
using namespace cyberpi;

#define CMD_SET_SPEED		0x13U
#define DPS_PER_RPM			6
#define STALL_DPS			20
#define STALL_US			200000U

/*  ポートごとの状態。オブジェクトをいくつ作っても共通。符号は Shield の向き */
static struct {
	int32_t	count, speed, power;	/* 最後に読めた値 */
	int		limit;					/* setPower() の制限 */
	int		drive;					/* 指令の向き（0: 止めている） */
	uint64_t	since;					/* その向きに回し始めた時刻 */
} state[2] = { { 0, 0, 0, 100, 0, 0U }, { 0, 0, 0, 100, 0, 0U } };

enum { RUN_STOP, RUN_POWER, RUN_SPEED };

/*
 *  mbot2_motor_speed() は整数の rpm しか受けず，刻みが 6 度/秒になる。命令の引数は float なので，
 *  度/秒 ÷ 6 をそのまま送る（浮動小数点の命令は使わず，ビットの並びを作る）。
 */
static bool
send_speed(const mbot2_dev_t *sh, int motor, int dps)
{
	uint32_t	bits = neurons_float_from_int(dps * 65536 / DPS_PER_RPM);

	if (bits != 0U) {
		bits -= 16U << 23;			/* 2^16 で割る */
	}
	return mbot2_dev_send(sh, MBOT2_KIND_SHIELD, CMD_SET_SPEED, "Bl", motor, (int) bits);
}

Motor::Motor(EPort port, EDirection direction, bool reset_count)
	: mIndex((port == EPort::PORT_EM2) ? 1 : 0),
	  mSign((direction == EDirection::CLOCKWISE) ? -1 : 1),
	  mHasError((port != EPort::PORT_EM1 && port != EPort::PORT_EM2) || getShield()->bus < 0)
{
	if (reset_count) {
		resetCount();
	}
}

void
Motor::resetCount() const
{
	if (mHasError) {
		return;
	}
	Lock	lock(EBus::MBOT2);

	if (check(mbot2_motor_reset_angle(getShield(), mIndex + 1))) {
		state[mIndex].count = 0;
	}
}

int32_t
Motor::getCount() const
{
	if (mHasError) {
		return 0;
	}
	Lock	lock(EBus::MBOT2);

	(void) check(mbot2_motor_get_angle(getShield(), mIndex + 1, &state[mIndex].count));
	return mSign * state[mIndex].count;
}

int32_t
Motor::getSpeed() const
{
	if (mHasError) {
		return 0;
	}
	Lock	lock(EBus::MBOT2);
	int32_t	mrpm;

	if (check(mbot2_motor_get_speed(getShield(), mIndex + 1, &mrpm))) {
		state[mIndex].speed = mrpm * DPS_PER_RPM / 1000;
	}
	return mSign * state[mIndex].speed;
}

int32_t
Motor::getPower() const
{
	if (mHasError) {
		return 0;
	}
	Lock	lock(EBus::MBOT2);
	int32_t	milli;

	if (check(mbot2_motor_get_power(getShield(), mIndex + 1, &milli))) {
		state[mIndex].power = (milli + ((milli >= 0) ? 500 : -500)) / 1000;
	}
	return mSign * state[mIndex].power;
}

/*  power と speed は，片方だけを使う */
void
Motor::run(int command, int power, int speed) const
{
	if (mHasError) {
		return;
	}
	Lock				lock(EBus::MBOT2);
	const mbot2_dev_t	*sh = getShield();
	auto				&st = state[mIndex];
	int					drive = 0;
	bool				ok;

	if (command == RUN_POWER) {
		power = mSign * clamp(power, -st.limit, st.limit);
		drive = (power > 0) - (power < 0);
		ok = mbot2_motor_power(sh, mIndex + 1, power);
	}
	else if (command == RUN_SPEED) {
		speed = mSign * clamp(speed, -MBOT2_SPEED_MAX * DPS_PER_RPM, MBOT2_SPEED_MAX * DPS_PER_RPM);
		drive = (speed > 0) - (speed < 0);
		ok = send_speed(sh, mIndex + 1, speed);
	}
	else {
		ok = mbot2_motor_release(sh, mIndex + 1);
	}
	(void) check(ok);
	if (drive != st.drive) {
		st.drive = drive;
		st.since = now();
	}
}

void
Motor::setSpeed(int speed) const
{
	run(RUN_SPEED, 0, speed);
}

void
Motor::setPower(int power) const
{
	run(RUN_POWER, power, 0);
}

void
Motor::stop() const
{
	run(RUN_STOP, 0, 0);
}

void
Motor::brake() const
{
	run(RUN_POWER, 0, 0);
}

void
Motor::hold() const
{
	run(RUN_SPEED, 0, 0);
}

bool
Motor::isStalled() const
{
	if (mHasError) {
		return false;
	}
	Lock		lock(EBus::MBOT2);
	const auto	&st = state[mIndex];
	int32_t		mrpm;

	if (st.drive == 0 || now() - st.since < STALL_US
			|| !check(mbot2_motor_get_speed(getShield(), mIndex + 1, &mrpm))) {
		return false;
	}
	return st.drive * mrpm * DPS_PER_RPM < STALL_DPS * 1000;
}

int32_t
Motor::setDutyLimit(int duty_limit) const
{
	if (mHasError) {
		return 100;
	}
	Lock	lock(EBus::MBOT2);
	int32_t	old = state[mIndex].limit;

	state[mIndex].limit = clamp(duty_limit, 0, 100);
	return old;
}

void
Motor::restoreDutyLimit(int old_value) const
{
	(void) setDutyLimit(old_value);
}
