/*
 *  ボタン・ライト・バッテリー・時計。説明は 各ヘッダ。
 */
#include "Battery.h"
#include "Button.h"
#include "Clock.h"
#include "Light.h"
#include "internal.h"

using namespace cyberpi_api;
using namespace cyberpi;

/*
 *  バッテリー
 */
uint16_t
Battery::getVoltage(void) const
{
	const mbot2_dev_t	*sh = getShield();
	Lock				lock(EBus::MBOT2);
	int32_t				mv;

	return check(mbot2_battery_mv(sh, &mv)) ? static_cast<uint16_t>(mv) : 0;
}

bool
Battery::hasError() const
{
	return getShield()->bus < 0;
}

/*
 *  ボタン
 */
static bool
pressed(uint16_t mask)
{
	Lock		lock(EBus::HUB);
	uint16_t	keys;

	return check(cyberpi_buttons(&keys)) && (keys & mask) != 0U;
}

bool Button::isLeftPressed() { return pressed(CYBERPI_KEY_LEFT); }
bool Button::isCenterPressed() { return pressed(CYBERPI_KEY_CENTER); }
bool Button::isRightPressed() { return pressed(CYBERPI_KEY_RIGHT); }
bool Button::isBluetoothPressed() { return pressed(CYBERPI_KEY_MENU); }
bool Button::hasError() const { return !boardOk; }

/*
 *  ライト
 */
static void
set_led(int h, int s, int v)
{
	h = h % 360;
	s = clamp(s, 0, 100);
	v = clamp(v, 0, 100);

	/*  max と min の間を，色相 60 度ごとに上がる・下がる */
	int		max = 255 * v / 100, min = max * (100 - s) / 100, f = h % 60;
	int		up = min + (max - min) * f / 60, down = max - (max - min) * f / 60;
	int		rgb[6][3] = {
		{ max, up, min }, { down, max, min }, { min, max, up },
		{ min, down, max }, { up, min, max }, { max, min, down }
	};
	const int	*c = rgb[h / 60];
	bool		ok = true;
	Lock		lock(EBus::HUB);

	for (int i = 0; i < CYBERPI_NUM_LED; i++) {
		ok = cyberpi_led(i, static_cast<uint8_t>(c[0]), static_cast<uint8_t>(c[1]), static_cast<uint8_t>(c[2])) && ok;
	}
	(void) check(ok);
}

void
Light::turnOnHSV(Light::HSV &colorHSV)
{
	set_led(colorHSV.h, colorHSV.s, colorHSV.v);
}

void
Light::turnOnColor(Light::EColor color)
{
	/*  EColor の順。値は SPIKE の C API（pbio/color.h）と同じ */
	static const HSV	table[] = {
		{ 0U, 0U, 0U }, { 0U, 0U, 10U }, { 0U, 0U, 50U }, { 0U, 0U, 100U },
		{ 0U, 100U, 100U }, { 30U, 100U, 50U }, { 30U, 100U, 100U }, { 60U, 100U, 100U },
		{ 120U, 100U, 100U }, { 150U, 100U, 100U }, { 180U, 100U, 100U }, { 240U, 100U, 100U },
		{ 270U, 100U, 100U }, { 300U, 100U, 100U }
	};
	const HSV	&c = table[clamp(static_cast<int>(color), 0, static_cast<int>(EColor::MAGENTA))];

	set_led(c.h, c.s, c.v);
}

void
Light::turnOff() const
{
	set_led(0, 0, 0);
}

bool
Light::hasError() const
{
	return !boardOk;
}

/*
 *  時計
 */
Clock::Clock(void)
	: mStartClock(getTim())
{
}

void
Clock::reset(void)
{
	mStartClock = getTim();
}

uint64_t
Clock::now(void) const
{
	return getTim() - mStartClock;
}

uint64_t
Clock::getTim()
{
	return cyberpi::now();
}
