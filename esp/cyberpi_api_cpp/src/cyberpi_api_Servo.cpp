/*
 *  サーボ。説明は Servo.h。
 */
#include "Servo.h"
#include "internal.h"

using namespace cyberpi_api;
using namespace cyberpi;

static int32_t	last[MBOT2_NUM_SERVO];		/* 最後に読めた値 */

/*  サーボのポートなら 1〜4，それ以外は 0 */
static uint8_t
number(EPort port)
{
	switch (port) {
	case EPort::PORT_S1:
		return 1U;
	case EPort::PORT_S2:
		return 2U;
	case EPort::PORT_S3:
		return 3U;
	case EPort::PORT_S4:
		return 4U;
	default:
		return 0U;
	}
}

Servo::Servo(EPort port, int min_angle, int max_angle)
	: mNumber(number(port)),
	  mMin(static_cast<uint8_t>(clamp(min_angle, 0, MBOT2_SERVO_MAX))),
	  mMax(static_cast<uint8_t>(clamp<int>(max_angle, mMin, MBOT2_SERVO_MAX))),
	  mHasError(mNumber == 0U || getShield()->bus < 0)
{
}

void
Servo::setAngle(int angle) const
{
	if (mHasError) {
		return;
	}
	Lock	lock(EBus::MBOT2);

	(void) check(mbot2_servo_set(getShield(), mNumber, clamp<int>(angle, mMin, mMax)));
}

/*  Shield の増減の命令は範囲を制限できないので，読んで足してから指令する。読めなければ動かさない */
void
Servo::addAngle(int diff) const
{
	if (mHasError) {
		return;
	}
	Lock	lock(EBus::MBOT2);
	int32_t	angle;

	if (check(mbot2_servo_get(getShield(), mNumber, &angle))) {
		setAngle(static_cast<int>(angle) + clamp(diff, -MBOT2_SERVO_MAX, MBOT2_SERVO_MAX));
	}
}

int32_t
Servo::getAngle() const
{
	if (mHasError) {
		return 0;
	}
	Lock	lock(EBus::MBOT2);

	(void) check(mbot2_servo_get(getShield(), mNumber, &last[mNumber - 1]));
	return last[mNumber - 1];
}

void
Servo::release() const
{
	if (mHasError) {
		return;
	}
	Lock	lock(EBus::MBOT2);

	(void) check(mbot2_servo_release(getShield(), mNumber));
}
