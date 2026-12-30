/*
 *  超音波センサ。説明は UltrasonicSensor.h。
 */
#include "UltrasonicSensor.h"
#include "internal.h"

using namespace cyberpi_api;
using namespace cyberpi;

UltrasonicSensor::UltrasonicSensor(EPort port)
	: mHasError(port != EPort::PORT_MBUILD2 || getUltrasonic()->bus < 0)
{
}

int32_t
UltrasonicSensor::getDistance() const
{
	if (mHasError) {
		return -1;
	}
	Lock	lock(EBus::MBOT2);
	int32_t	mm;

	return (check(mbot2_ultrasonic_mm(getUltrasonic(), &mm)) && mm < MBOT2_ULTRASONIC_MAX_MM) ? mm : -1;
}

void
UltrasonicSensor::setLight(int32_t bv1, int32_t bv2, int32_t bv3, int32_t bv4) const
{
	if (mHasError) {
		return;
	}
	const int32_t	bv[4] = { bv1, bv2, bv3, bv4 };
	uint8_t			led[MBOT2_ULTRASONIC_LEDS];

	for (int i = 0; i < MBOT2_ULTRASONIC_LEDS; i++) {
		led[i] = static_cast<uint8_t>(clamp<int32_t>(bv[i / 2], 0, MBOT2_ULTRASONIC_LED_MAX));
	}
	Lock	lock(EBus::MBOT2);

	(void) check(mbot2_ultrasonic_led_set(getUltrasonic(), led));
}
